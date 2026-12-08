#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
批量拉取 tree-sitter 语法源码到 third_party/grammars/tree-sitter-<name>/。

只取两样东西：src/（parser.c / scanner.c / tree_sitter 头）和 queries/highlights.scm。
语法仓库里 parser.c 是生成好并提交的，不需要 tree-sitter-cli。

用法：
  python tools/fetch_grammars.py            # 只补缺失的
  python tools/fetch_grammars.py --force    # 全部重新拉

依赖：curl（走 ghfast.top 镜像，本机直连 github.com 会 502）
"""

import os
import shutil
import subprocess
import sys
import tarfile
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST = os.path.join(ROOT, "third_party", "grammars")

# (语法名, owner/repo, 源码子目录, 备注)
# 子目录为空表示仓库根就是语法；php/ocaml/markdown 这类仓库里有多份语法
GRAMMARS = [
    # ---- 官方 tree-sitter org ----
    ("c-sharp", "tree-sitter/tree-sitter-c-sharp", ""),
    ("php", "tree-sitter/tree-sitter-php", "php"),
    ("ruby", "tree-sitter/tree-sitter-ruby", ""),
    ("scala", "tree-sitter/tree-sitter-scala", ""),
    ("swift", "tree-sitter/tree-sitter-swift", ""),
    ("toml", "tree-sitter/tree-sitter-toml", ""),
    ("ocaml", "tree-sitter/tree-sitter-ocaml", "grammars/ocaml"),
    ("julia", "tree-sitter/tree-sitter-julia", ""),
    ("haskell", "tree-sitter/tree-sitter-haskell", ""),
    ("verilog", "tree-sitter/tree-sitter-verilog", ""),
    # ---- tree-sitter-grammars ----
    ("lua", "tree-sitter-grammars/tree-sitter-lua", ""),
    ("yaml", "tree-sitter-grammars/tree-sitter-yaml", ""),
    ("xml", "tree-sitter-grammars/tree-sitter-xml", "xml"),
    ("diff", "tree-sitter-grammars/tree-sitter-diff", ""),
    ("make", "tree-sitter-grammars/tree-sitter-make", ""),
    ("markdown", "tree-sitter-grammars/tree-sitter-markdown", "tree-sitter-markdown"),
    ("zig", "tree-sitter-grammars/tree-sitter-zig", ""),
    ("kotlin", "tree-sitter-grammars/tree-sitter-kotlin", ""),
    ("objc", "tree-sitter-grammars/tree-sitter-objc", ""),
    ("hcl", "tree-sitter-grammars/tree-sitter-hcl", ""),
    ("glsl", "tree-sitter-grammars/tree-sitter-glsl", ""),
    ("vim", "tree-sitter-grammars/tree-sitter-vim", ""),
    ("query", "tree-sitter-grammars/tree-sitter-query", ""),
    ("scss", "tree-sitter-grammars/tree-sitter-scss", ""),
    ("vue", "tree-sitter-grammars/tree-sitter-vue", ""),
    ("svelte", "tree-sitter-grammars/tree-sitter-svelte", ""),
    ("properties", "tree-sitter-grammars/tree-sitter-properties", ""),
    ("csv", "tree-sitter-grammars/tree-sitter-csv", ""),
    # ---- 其它活跃仓库 ----
    ("cmake", "uyha/tree-sitter-cmake", ""),
    ("dockerfile", "camdencheek/tree-sitter-dockerfile", ""),
    ("powershell", "airbus-cert/tree-sitter-powershell", ""),
    ("proto", "mitchellh/tree-sitter-proto", ""),
    # ---- 2026-11 新增：第二批 15 种语言 ----
    ("dart", "UserNobody14/tree-sitter-dart", ""),
    ("elixir", "elixir-lang/tree-sitter-elixir", ""),
    ("perl", "tree-sitter-perl/tree-sitter-perl", ""),
    ("r", "r-lib/tree-sitter-r", ""),
    ("fsharp", "ionide/tree-sitter-fsharp", "fsharp"),
    ("clojure", "sogaiu/tree-sitter-clojure", ""),
    ("graphql", "bkegley/tree-sitter-graphql", ""),
    ("latex", "latex-lsp/tree-sitter-latex", ""),
    ("typst", "uben0/tree-sitter-typst", ""),
    ("nix", "nix-community/tree-sitter-nix", ""),
    ("meson", "tree-sitter-grammars/tree-sitter-meson", ""),
    ("just", "IndianBoy42/tree-sitter-just", ""),
    ("systemverilog", "gmlarumbe/tree-sitter-systemverilog", ""),
    ("wgsl", "szebniok/tree-sitter-wgsl", ""),
    # less 不在 nvim-treesitter 清单里，取 Helix 使用的仓库
    ("less", "jimliang/tree-sitter-less", ""),
    # ---- 2026-11 第三批候选（体检后只保留能编译的） ----
    ("erlang", "WhatsApp/tree-sitter-erlang", ""),
    ("nim", "alaviss/tree-sitter-nim", ""),
    ("d", "gdamore/tree-sitter-d", ""),
    ("ada", "briot/tree-sitter-ada", ""),
    ("fortran", "stadelmanma/tree-sitter-fortran", ""),
    ("matlab", "acristoffers/tree-sitter-matlab", ""),
    ("groovy", "murtaza64/tree-sitter-groovy", ""),
    ("solidity", "JoranHonig/tree-sitter-solidity", ""),
    ("gleam", "gleam-lang/tree-sitter-gleam", ""),
    ("commonlisp", "tree-sitter-grammars/tree-sitter-commonlisp", ""),
    ("racket", "6cdh/tree-sitter-racket", ""),
    ("elm", "elm-tooling/tree-sitter-elm", ""),
    ("rescript", "rescript-lang/tree-sitter-rescript", ""),
    ("astro", "virchau13/tree-sitter-astro", ""),
    ("jsdoc", "tree-sitter/tree-sitter-jsdoc", ""),
    ("rst", "stsewd/tree-sitter-rst", ""),
    ("mermaid", "monaqa/tree-sitter-mermaid", ""),
    ("json5", "Joakker/tree-sitter-json5", ""),
    ("starlark", "tree-sitter-grammars/tree-sitter-starlark", ""),
    ("nginx", "opa-oz/tree-sitter-nginx", ""),
    ("rego", "FallenAngel97/tree-sitter-rego", ""),
    ("vhdl", "jpt13653903/tree-sitter-vhdl", ""),
    ("hlsl", "tree-sitter-grammars/tree-sitter-hlsl", ""),
    ("regex", "tree-sitter/tree-sitter-regex", ""),
    ("gdscript", "PrestonKnopp/tree-sitter-gdscript", ""),
    # ---- 2026-11 第四批候选（体检后只保留能编译的） ----
    ("pascal", "Isopod/tree-sitter-pascal", ""),
    ("crystal", "crystal-lang-tools/tree-sitter-crystal", ""),
    ("v", "vlang/v-analyzer", "tree_sitter_v"),
    ("odin", "tree-sitter-grammars/tree-sitter-odin", ""),
    ("tcl", "tree-sitter-grammars/tree-sitter-tcl", ""),
    ("awk", "Beaglefoot/tree-sitter-awk", ""),
    ("fish", "ram02z/tree-sitter-fish", ""),
    ("jinja", "cathaysia/tree-sitter-jinja", "tree-sitter-jinja"),
    ("pug", "zealot128/tree-sitter-pug", ""),
    ("twig", "gbprod/tree-sitter-twig", ""),
    ("liquid", "hankthetank27/tree-sitter-liquid", ""),
    ("org", "milisims/tree-sitter-org", ""),
    ("dot", "rydesun/tree-sitter-dot", ""),
    ("djot", "treeman/tree-sitter-djot", ""),
    ("bibtex", "latex-lsp/tree-sitter-bibtex", ""),
    ("kdl", "tree-sitter-grammars/tree-sitter-kdl", ""),
    ("cue", "eonpatapon/tree-sitter-cue", ""),
    ("dhall", "jbellerb/tree-sitter-dhall", ""),
    ("jsonnet", "sourcegraph/tree-sitter-jsonnet", ""),
    ("editorconfig", "ValdezFOmar/tree-sitter-editorconfig", ""),
    ("gitcommit", "gbprod/tree-sitter-gitcommit", ""),
    ("gitignore", "shunsambongi/tree-sitter-gitignore", ""),
    ("http", "rest-nvim/tree-sitter-http", ""),
    ("hurl", "pfeiferj/tree-sitter-hurl", ""),
    ("cuda", "tree-sitter-grammars/tree-sitter-cuda", ""),
    ("llvm", "benwilliamgraham/tree-sitter-llvm", ""),
    ("asm", "RubixDev/tree-sitter-asm", ""),
    ("promql", "MichaHoffmann/tree-sitter-promql", ""),
    # ---- 2026-11 第五批候选（体检后只保留能编译的） ----
    ("bicep", "tree-sitter-grammars/tree-sitter-bicep", ""),
    ("capnp", "tree-sitter-grammars/tree-sitter-capnp", ""),
    ("thrift", "tree-sitter-grammars/tree-sitter-thrift", ""),
    ("pkl", "apple/tree-sitter-pkl", ""),
    ("qmljs", "yuja/tree-sitter-qmljs", ""),
    ("smali", "tree-sitter-grammars/tree-sitter-smali", ""),
    ("prisma", "victorhqc/tree-sitter-prisma", ""),
    ("jq", "flurie/tree-sitter-jq", ""),
    ("sparql", "GordianDziwis/tree-sitter-sparql", ""),
    ("prql", "PRQL/tree-sitter-prql", "psv"),
    ("ninja", "alemuller/tree-sitter-ninja", ""),
    ("vala", "vala-lang/tree-sitter-vala", ""),
    ("nasm", "naclsn/tree-sitter-nasm", ""),
    ("mlir", "artagnon/tree-sitter-mlir", ""),
    ("git_config", "the-mikedavis/tree-sitter-git-config", ""),
    ("gitattributes", "tree-sitter-grammars/tree-sitter-gitattributes", ""),
    ("git_rebase", "the-mikedavis/tree-sitter-git-rebase", ""),
    ("blade", "EmranMR/tree-sitter-blade", ""),
    ("embedded_template", "tree-sitter/tree-sitter-embedded-template", ""),
    ("razor", "tris203/tree-sitter-razor", ""),
    ("slim", "theoo/tree-sitter-slim", ""),
    ("hjson", "winston0410/tree-sitter-hjson", ""),
    ("nickel", "nickel-lang/tree-sitter-nickel", ""),
    # ---- 2026-11 第六批候选（体检后只保留能编译的） ----
    ("purescript", "postsolar/tree-sitter-purescript", ""),
    ("idris", "kayhide/tree-sitter-idris", ""),
    ("c3", "c3lang/tree-sitter-c3", ""),
    ("smithy", "indoorvivants/tree-sitter-smithy", ""),
    ("typespec", "happenslol/tree-sitter-typespec", ""),
    ("hocon", "antosha417/tree-sitter-hocon", ""),
    ("textproto", "PorterAtGoogle/tree-sitter-textproto", ""),
    ("ron", "tree-sitter-grammars/tree-sitter-ron", ""),
    ("ledger", "cbarrete/tree-sitter-ledger", ""),
    ("beancount", "polarmutex/tree-sitter-beancount", ""),
    ("elvish", "elves/tree-sitter-elvish", ""),
    ("slint", "slint-ui/tree-sitter-slint", ""),
    ("groq", "ajrussellaudio/tree-sitter-groq", ""),
    ("vrl", "belltoy/tree-sitter-vrl", ""),
    ("ql", "tree-sitter/tree-sitter-ql", ""),
    ("gdshader", "airblast-dev/tree-sitter-gdshader", ""),
    ("ispc", "tree-sitter-grammars/tree-sitter-ispc", ""),
    ("caddy", "opa-oz/tree-sitter-caddy", ""),
    ("gn", "tree-sitter-grammars/tree-sitter-gn", ""),
    ("vento", "ventojs/tree-sitter-vento", ""),
    # ---- 2026-11 第七批候选（体检后只保留能编译的） ----
    ("hack", "slackhq/tree-sitter-hack", ""),
    ("hare", "tree-sitter-grammars/tree-sitter-hare", ""),
    ("inko", "inko-lang/tree-sitter-inko", ""),
    ("pony", "tree-sitter-grammars/tree-sitter-pony", ""),
    ("roc", "faldor20/tree-sitter-roc", ""),
    ("wing", "winglang/tree-sitter-wing", ""),
    ("fennel", "alexmozaidze/tree-sitter-fennel", ""),
    ("eex", "connorlay/tree-sitter-eex", ""),
    ("glimmer", "ember-tooling/tree-sitter-glimmer", ""),
    ("htmldjango", "interdependence/tree-sitter-htmldjango", ""),
    ("gotmpl", "ngalaiko/tree-sitter-go-template", ""),
    ("vimdoc", "neovim/tree-sitter-vimdoc", ""),
    ("rnoweb", "bamonroe/tree-sitter-rnoweb", ""),
    ("gomod", "camdencheek/tree-sitter-go-mod", ""),
    ("gowork", "omertuc/tree-sitter-go-work", ""),
    ("gosum", "tree-sitter-grammars/tree-sitter-go-sum", ""),
    ("puppet", "tree-sitter-grammars/tree-sitter-puppet", ""),
    ("zsh", "georgeharker/tree-sitter-zsh", ""),
    ("kconfig", "tree-sitter-grammars/tree-sitter-kconfig", ""),
    ("circom", "Decurity/tree-sitter-circom", ""),
    # ---- 2026-11 第八批候选（体检后只保留能编译的） ----
    ("arduino", "tree-sitter-grammars/tree-sitter-arduino", ""),
    ("bitbake", "tree-sitter-grammars/tree-sitter-bitbake", ""),
    ("devicetree", "joelspadin/tree-sitter-devicetree", ""),
    ("fidl", "google/tree-sitter-fidl", ""),
    ("idl", "cathaysia/tree-sitter-idl", ""),
    ("janet_simple", "sogaiu/tree-sitter-janet-simple", ""),
    ("kcl", "kcl-lang/tree-sitter-kcl", ""),
    ("linkerscript", "tree-sitter-grammars/tree-sitter-linkerscript", ""),
    ("rbs", "joker1007/tree-sitter-rbs", ""),
    ("slang", "tree-sitter-grammars/tree-sitter-slang", ""),
    ("sourcepawn", "nilshelmig/tree-sitter-sourcepawn", ""),
    ("squirrel", "tree-sitter-grammars/tree-sitter-squirrel", ""),
    ("sproto", "hanxi/tree-sitter-sproto", ""),
    ("ssh_config", "tree-sitter-grammars/tree-sitter-ssh-config", ""),
    ("systemtap", "ok-ryoko/tree-sitter-systemtap", ""),
    ("tiger", "ambroisie/tree-sitter-tiger", ""),
    ("vhs", "charmbracelet/tree-sitter-vhs", ""),
    ("xresources", "ValdezFOmar/tree-sitter-xresources", ""),
    ("robots_txt", "opa-oz/tree-sitter-robots-txt", ""),
    ("desktop", "ValdezFOmar/tree-sitter-desktop", ""),
    # ---- 第九批（root + 自带 parser.c 的零成本候选）----
    ("authzed", "mleonidas/tree-sitter-authzed", ""),
    ("bass", "vito/tree-sitter-bass", ""),
    ("brightscript", "ajdelcimmuto/tree-sitter-brightscript", ""),
    ("cairo", "tree-sitter-grammars/tree-sitter-cairo", ""),
    ("bpftrace", "sgruszka/tree-sitter-bpftrace", ""),
    ("cooklang", "addcninblue/tree-sitter-cooklang", ""),
    ("corn", "jakestanger/tree-sitter-corn", ""),
    ("faust", "khiner/tree-sitter-faust", ""),
    ("firrtl", "tree-sitter-grammars/tree-sitter-firrtl", ""),
    ("gap", "gap-system/tree-sitter-gap", ""),
    ("gnuplot", "dpezto/tree-sitter-gnuplot", ""),
    ("goctl", "chaozwn/tree-sitter-goctl", ""),
    ("godot_resource", "PrestonKnopp/tree-sitter-godot-resource", ""),
    ("gren", "MaeBrooks/tree-sitter-gren", ""),
    ("hyprlang", "tree-sitter-grammars/tree-sitter-hyprlang", ""),
    ("kos", "kos-lang/tree-sitter-kos", ""),
    ("liquidsoap", "savonet/tree-sitter-liquidsoap", ""),
    ("nqc", "tree-sitter-grammars/tree-sitter-nqc", ""),
    ("rasi", "Fymyte/tree-sitter-rasi", ""),
    ("requirements", "tree-sitter-grammars/tree-sitter-requirements", ""),
    ("robot", "Hubro/tree-sitter-robot", ""),
    ("typoscript", "Teddytrombone/tree-sitter-typoscript", ""),
    ("wgsl_bevy", "tree-sitter-grammars/tree-sitter-wgsl-bevy", ""),
    ("qmldir", "tree-sitter-grammars/tree-sitter-qmldir", ""),
    # ---- 第十批：注册表里剩余的全部语言 ----
    ("agda", "tree-sitter/tree-sitter-agda", ""),
    ("angular", "dlvandenberg/tree-sitter-angular", ""),
    ("apex", "aheber/tree-sitter-sfapex", "apex"),
    ("bp", "ambroisie/tree-sitter-bp", ""),
    ("c_sharp", "tree-sitter/tree-sitter-c-sharp", ""),
    ("chatito", "tree-sitter-grammars/tree-sitter-chatito", ""),
    ("comment", "stsewd/tree-sitter-comment", ""),
    ("cpon", "tree-sitter-grammars/tree-sitter-cpon", ""),
    ("disassembly", "ColinKennedy/tree-sitter-disassembly", ""),
    ("doxygen", "tree-sitter-grammars/tree-sitter-doxygen", ""),
    ("dtd", "tree-sitter-grammars/tree-sitter-xml", "dtd"),
    ("earthfile", "glehmann/tree-sitter-earthfile", ""),
    ("ebnf", "RubixDev/ebnf", "crates/tree-sitter-ebnf"),
    ("eds", "uyha/tree-sitter-eds", ""),
    ("elsa", "glapa-grossklag/tree-sitter-elsa", ""),
    ("enforce", "simonvic/tree-sitter-enforce", ""),
    ("facility", "FacilityApi/tree-sitter-facility", ""),
    ("foam", "FoamScience/tree-sitter-foam", ""),
    ("forth", "AlexanderBrevig/tree-sitter-forth", ""),
    ("fsh", "mgramigna/tree-sitter-fsh", ""),
    ("func", "tree-sitter-grammars/tree-sitter-func", ""),
    ("gaptst", "gap-system/tree-sitter-gaptst", ""),
    ("glimmer_javascript", "NullVoxPopuli/tree-sitter-glimmer-javascript", ""),
    ("glimmer_typescript", "NullVoxPopuli/tree-sitter-glimmer-typescript", ""),
    ("gpg", "tree-sitter-grammars/tree-sitter-gpg-config", ""),
    ("gstlaunch", "tree-sitter-grammars/tree-sitter-gstlaunch", ""),
    ("haskell_persistent", "MercuryTechnologies/tree-sitter-haskell-persistent", ""),
    ("heex", "connorlay/tree-sitter-heex", ""),
    ("helm", "ngalaiko/tree-sitter-go-template", "dialects/helm"),
    ("hoon", "urbit-pilled/tree-sitter-hoon", ""),
    ("ini", "justinmk/tree-sitter-ini", ""),
    ("javadoc", "rmuir/tree-sitter-javadoc", ""),
    ("jinja_inline", "cathaysia/tree-sitter-jinja", "tree-sitter-jinja_inline"),
    ("jjdescription", "ribru17/tree-sitter-jjdescription", ""),
    ("kitty", "OXY2DEV/tree-sitter-kitty", ""),
    ("koto", "koto-lang/tree-sitter-koto", ""),
    ("kusto", "Willem-J-an/tree-sitter-kusto", ""),
    ("lalrpop", "traxys/tree-sitter-lalrpop", ""),
    ("leo", "r001/tree-sitter-leo", ""),
    ("luadoc", "tree-sitter-grammars/tree-sitter-luadoc", ""),
    ("luap", "tree-sitter-grammars/tree-sitter-luap", ""),
    ("luau", "tree-sitter-grammars/tree-sitter-luau", ""),
    ("m68k", "grahambates/tree-sitter-m68k", ""),
    ("markdown_inline", "tree-sitter-grammars/tree-sitter-markdown", "tree-sitter-markdown-inline"),
    ("menhir", "Kerl13/tree-sitter-menhir", ""),
    ("nim_format_string", "aMOPel/tree-sitter-nim-format-string", ""),
    ("nu", "nushell/tree-sitter-nu", ""),
    ("objdump", "ColinKennedy/tree-sitter-objdump", ""),
    ("ocaml_interface", "tree-sitter/tree-sitter-ocaml", "grammars/interface"),
    ("ocamllex", "atom-ocaml/tree-sitter-ocamllex", ""),
    ("passwd", "ath3/tree-sitter-passwd", ""),
    ("pem", "tree-sitter-grammars/tree-sitter-pem", ""),
    ("php_only", "tree-sitter/tree-sitter-php", "php_only"),
    ("phpdoc", "claytonrcarter/tree-sitter-phpdoc", ""),
    ("pioasm", "leo60228/tree-sitter-pioasm", ""),
    ("po", "tree-sitter-grammars/tree-sitter-po", ""),
    ("pod", "tree-sitter-perl/tree-sitter-pod", ""),
    ("poe_filter", "tree-sitter-grammars/tree-sitter-poe-filter", ""),
    ("printf", "tree-sitter-grammars/tree-sitter-printf", ""),
    ("psv", "tree-sitter-grammars/tree-sitter-csv", "psv"),
    ("pymanifest", "tree-sitter-grammars/tree-sitter-pymanifest", ""),
    ("ralph", "alephium/tree-sitter-ralph", ""),
    ("re2c", "tree-sitter-grammars/tree-sitter-re2c", ""),
    ("readline", "tree-sitter-grammars/tree-sitter-readline", ""),
    ("rifleconf", "purarue/tree-sitter-rifleconf", ""),
    ("runescript", "2004Scape/tree-sitter-runescript", ""),
    ("scfg", "rockorager/tree-sitter-scfg", ""),
    ("scheme", "6cdh/tree-sitter-scheme", ""),
    ("sflog", "aheber/tree-sitter-sfapex", "sflog"),
    ("snakemake", "osthomas/tree-sitter-snakemake", ""),
    ("snl", "minijackson/tree-sitter-snl", ""),
    ("soql", "aheber/tree-sitter-sfapex", "soql"),
    ("sosl", "aheber/tree-sitter-sfapex", "sosl"),
    ("strace", "sigmaSd/tree-sitter-strace", ""),
    ("styled", "mskelton/tree-sitter-styled", ""),
    ("supercollider", "madskjeldgaard/tree-sitter-supercollider", ""),
    ("superhtml", "kristoff-it/superhtml", "tree-sitter-superhtml"),
    ("surface", "connorlay/tree-sitter-surface", ""),
    ("sway", "FuelLabs/tree-sitter-sway", ""),
    ("sxhkdrc", "RaafatTurki/tree-sitter-sxhkdrc", ""),
    ("t32", "xasc/tree-sitter-t32", ""),
    ("tablegen", "tree-sitter-grammars/tree-sitter-tablegen", ""),
    ("tact", "tact-lang/tree-sitter-tact", ""),
    ("teal", "euclidianAce/tree-sitter-teal", ""),
    ("templ", "vrischmann/tree-sitter-templ", ""),
    ("tera", "uncenter/tree-sitter-tera", ""),
    ("terraform", "MichaHoffmann/tree-sitter-hcl", "dialects/terraform"),
    ("tlaplus", "tlaplus-community/tree-sitter-tlaplus", ""),
    ("todotxt", "arnarg/tree-sitter-todotxt", ""),
    ("tsv", "tree-sitter-grammars/tree-sitter-csv", "tsv"),
    ("tsx", "tree-sitter/tree-sitter-typescript", "tsx"),
    ("turtle", "GordianDziwis/tree-sitter-turtle", ""),
    ("udev", "tree-sitter-grammars/tree-sitter-udev", ""),
    ("ungrammar", "tree-sitter-grammars/tree-sitter-ungrammar", ""),
    ("unison", "kylegoetz/tree-sitter-unison", ""),
    ("usd", "ColinKennedy/tree-sitter-usd", ""),
    ("uxntal", "tree-sitter-grammars/tree-sitter-uxntal", ""),
    ("wit", "bytecodealliance/tree-sitter-wit", ""),
    ("wxml", "BlockLune/tree-sitter-wxml", ""),
    ("xcompose", "tree-sitter-grammars/tree-sitter-xcompose", ""),
    ("yang", "Hubro/tree-sitter-yang", ""),
    ("yuck", "tree-sitter-grammars/tree-sitter-yuck", ""),
    ("ziggy", "kristoff-it/ziggy", "tree-sitter-ziggy"),
    ("ziggy_schema", "kristoff-it/ziggy", "tree-sitter-ziggy-schema"),
]

# 注意：DerekStride/tree-sitter-sql 仓库里没有提交生成的 parser.c，需要先用
# tree-sitter-cli 生成，所以没放进来自动拉取。
MIRRORS = [
    "https://ghfast.top/https://github.com/%s/archive/refs/heads/%s.tar.gz",
    "https://gh-proxy.com/https://github.com/%s/archive/refs/heads/%s.tar.gz",
]


def download(repo: str, out_dir: str) -> str:
    """下载仓库默认分支的 tarball，返回解压后的根目录。"""
    for mirror in MIRRORS:
        for branch in ("master", "main"):
            url = mirror % (repo, branch)
            tgz = os.path.join(out_dir, "repo.tar.gz")
            rc = subprocess.call(
                ["curl", "-sSL", "-m", "180", "-o", tgz, url],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if rc != 0 or not os.path.exists(tgz) or os.path.getsize(tgz) < 4096:
                continue
            try:
                with tarfile.open(tgz, "r:gz") as tf:
                    tf.extractall(out_dir)
            except Exception:
                continue
            entries = [e for e in os.listdir(out_dir)
                       if os.path.isdir(os.path.join(out_dir, e)) and e != "__MACOSX"]
            if entries:
                return os.path.join(out_dir, entries[0])
    return ""


def find_src(root: str, sub: str):
    """返回 (语法源码目录, highlights.scm 路径)。"""
    candidates = []
    if sub:
        candidates.append(os.path.join(root, sub))
    candidates.append(root)
    # 有些仓库把语法放在 <repo>/<name> 子目录里
    for name in os.listdir(root):
        p = os.path.join(root, name)
        if os.path.isdir(p):
            candidates.append(p)

    for c in candidates:
        if os.path.exists(os.path.join(c, "src", "parser.c")):
            scm = os.path.join(c, "queries", "highlights.scm")
            if not os.path.exists(scm):
                scm = os.path.join(root, "queries", "highlights.scm")
            return c, (scm if os.path.exists(scm) else "")
    return "", ""


def abi_version(parser_c: str) -> int:
    try:
        with open(parser_c, "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                if line.startswith("#define LANGUAGE_VERSION"):
                    return int(line.split()[-1])
    except Exception:
        pass
    return -1


def install(name: str, src_dir: str, scm: str) -> bool:
    dst = os.path.join(DEST, "tree-sitter-" + name)
    if os.path.exists(dst):
        shutil.rmtree(dst)
    os.makedirs(dst, exist_ok=True)
    shutil.copytree(os.path.join(src_dir, "src"), os.path.join(dst, "src"))
    if scm:
        os.makedirs(os.path.join(dst, "queries"), exist_ok=True)
        shutil.copy(scm, os.path.join(dst, "queries", "highlights.scm"))
    return True


def fetch_one(entry, force=False):
    """下载并体检单个语法。并发安全：每个任务用独立临时目录、写不同目标目录。"""
    name, repo, sub = entry
    dst = os.path.join(DEST, "tree-sitter-" + name)
    if os.path.exists(os.path.join(dst, "src", "parser.c")) and not force:
        return "skip", (name, 0, False)
    with tempfile.TemporaryDirectory() as tmp:
        root = download(repo, tmp)
        if not root:
            return "fail", (name, repo, "download failed")
        src_dir, scm = find_src(root, sub)
        if not src_dir:
            return "fail", (name, repo, "parser.c not found")
        abi = abi_version(os.path.join(src_dir, "src", "parser.c"))
        if abi > 15 or abi < 13:
            return "fail", (name, repo, "ABI %d out of 13..15" % abi)
        install(name, src_dir, scm)
        return "ok", (name, abi, bool(scm))


def main() -> int:
    from concurrent.futures import ThreadPoolExecutor, as_completed
    force = "--force" in sys.argv
    workers = 8
    if "--workers" in sys.argv:
        workers = int(sys.argv[sys.argv.index("--workers") + 1])
    ok, skipped, failed = [], [], []

    with ThreadPoolExecutor(max_workers=workers) as pool:
        futures = {pool.submit(fetch_one, e, force): e[0] for e in GRAMMARS}
        for fut in as_completed(futures):
            try:
                status, info = fut.result()
            except Exception as exc:
                failed.append((futures[fut], "?", "exception %s" % exc))
                continue
            if status == "ok":
                ok.append(info)
            elif status == "skip":
                skipped.append(info[0])
            else:
                failed.append(info)

    print("新增 %d 个，跳过 %d 个（已存在），失败 %d 个" % (len(ok), len(skipped), len(failed)))
    if ok:
        print("新增明细：")
        for name, abi, has_scm in sorted(ok):
            print("  %-20s ABI=%-3d highlights=%s" % (name, abi, "有" if has_scm else "无"))
    if failed:
        print("失败明细：")
        for name, repo, why in sorted(failed):
            print("  %-20s %-48s %s" % (name, repo, why))
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
