#include "stdafx.h"
#include "TsLanguages.h"

#include <windows.h>

#include <mutex>
#include <string>

#include "TsQueries.h"

// ===========================================================================
// 语法注册表（运行时从 grammars 目录加载 dll）
//
// 一份 tree-sitter 语法编译出来就是几 MB 的只读数据表（LR 状态机），
// 12 份静态链进 exe 会让体积从 1.5 MB 涨到 10 MB。所以每个语言单独编成
// ts-<name>.dll，首次用到时才 LoadLibrary：
//   - exe 保持轻量；
//   - 用户可以直接删掉不用的语言 dll，缺哪个就少哪个高亮；
//   - 纯文本编辑完全不加载任何 dll。
//
// dll 里的入口函数名固定为 tree_sitter_<name>（连字符变下划线），
// 由 parser.c 里的 TS_PUBLIC 导出（MSVC 下自动 __declspec(dllexport)）。
// ===========================================================================
namespace
{
struct STsLangEntry
{
    const char*    pszName; // tree-sitter 语法名
    const wchar_t* pszDll;  // 相对 exe 的 grammars 目录
    const char*    pszFunc; // 入口函数名
};

const STsLangEntry g_tsLangs[] = {
    {"c", L"ts-c.dll", "tree_sitter_c"},
    {"cpp", L"ts-cpp.dll", "tree_sitter_cpp"},
    {"c-sharp", L"ts-c-sharp.dll", "tree_sitter_c_sharp"},
    {"objc", L"ts-objc.dll", "tree_sitter_objc"},
    {"java", L"ts-java.dll", "tree_sitter_java"},
    {"kotlin", L"ts-kotlin.dll", "tree_sitter_kotlin"},
    {"scala", L"ts-scala.dll", "tree_sitter_scala"},
    {"swift", L"ts-swift.dll", "tree_sitter_swift"},
    {"go", L"ts-go.dll", "tree_sitter_go"},
    {"rust", L"ts-rust.dll", "tree_sitter_rust"},
    {"zig", L"ts-zig.dll", "tree_sitter_zig"},
    {"fsharp", L"ts-fsharp.dll", "tree_sitter_fsharp"},
    {"javascript", L"ts-javascript.dll", "tree_sitter_javascript"},
    {"typescript", L"ts-typescript.dll", "tree_sitter_typescript"},
    {"python", L"ts-python.dll", "tree_sitter_python"},
    {"ruby", L"ts-ruby.dll", "tree_sitter_ruby"},
    {"php", L"ts-php.dll", "tree_sitter_php"},
    {"lua", L"ts-lua.dll", "tree_sitter_lua"},
    {"powershell", L"ts-powershell.dll", "tree_sitter_powershell"},
    {"bash", L"ts-bash.dll", "tree_sitter_bash"},
    {"perl", L"ts-perl.dll", "tree_sitter_perl"},
    {"r", L"ts-r.dll", "tree_sitter_r"},
    {"dart", L"ts-dart.dll", "tree_sitter_dart"},
    {"groovy", L"ts-groovy.dll", "tree_sitter_groovy"},
    {"haskell", L"ts-haskell.dll", "tree_sitter_haskell"},
    {"ocaml", L"ts-ocaml.dll", "tree_sitter_ocaml"},
    {"julia", L"ts-julia.dll", "tree_sitter_julia"},
    {"clojure", L"ts-clojure.dll", "tree_sitter_clojure"},
    {"elixir", L"ts-elixir.dll", "tree_sitter_elixir"},
    {"erlang", L"ts-erlang.dll", "tree_sitter_erlang"},
    {"elm", L"ts-elm.dll", "tree_sitter_elm"},
    {"gleam", L"ts-gleam.dll", "tree_sitter_gleam"},
    {"rescript", L"ts-rescript.dll", "tree_sitter_rescript"},
    {"commonlisp", L"ts-commonlisp.dll", "tree_sitter_commonlisp"},
    {"racket", L"ts-racket.dll", "tree_sitter_racket"},
    {"nix", L"ts-nix.dll", "tree_sitter_nix"},
    {"nim", L"ts-nim.dll", "tree_sitter_nim"},
    {"d", L"ts-d.dll", "tree_sitter_d"},
    {"ada", L"ts-ada.dll", "tree_sitter_ada"},
    {"fortran", L"ts-fortran.dll", "tree_sitter_fortran"},
    {"matlab", L"ts-matlab.dll", "tree_sitter_matlab"},
    {"solidity", L"ts-solidity.dll", "tree_sitter_solidity"},
    {"gdscript", L"ts-gdscript.dll", "tree_sitter_gdscript"},
    {"vim", L"ts-vim.dll", "tree_sitter_vim"},
    {"pascal", L"ts-pascal.dll", "tree_sitter_pascal"},
    {"crystal", L"ts-crystal.dll", "tree_sitter_crystal"},
    {"v", L"ts-v.dll", "tree_sitter_v"},
    {"odin", L"ts-odin.dll", "tree_sitter_odin"},
    {"html", L"ts-html.dll", "tree_sitter_html"},
    {"css", L"ts-css.dll", "tree_sitter_css"},
    {"scss", L"ts-scss.dll", "tree_sitter_scss"},
    {"less", L"ts-less.dll", "tree_sitter_less"},
    {"vue", L"ts-vue.dll", "tree_sitter_vue"},
    {"svelte", L"ts-svelte.dll", "tree_sitter_svelte"},
    {"xml", L"ts-xml.dll", "tree_sitter_xml"},
    {"astro", L"ts-astro.dll", "tree_sitter_astro"},
    {"jsdoc", L"ts-jsdoc.dll", "tree_sitter_jsdoc"},
    {"graphql", L"ts-graphql.dll", "tree_sitter_graphql"},
    {"markdown", L"ts-markdown.dll", "tree_sitter_markdown"},
    {"qmljs", L"ts-qmljs.dll", "tree_sitter_qmljs"},
    {"jinja", L"ts-jinja.dll", "tree_sitter_jinja"},
    {"pug", L"ts-pug.dll", "tree_sitter_pug"},
    {"twig", L"ts-twig.dll", "tree_sitter_twig"},
    {"liquid", L"ts-liquid.dll", "tree_sitter_liquid"},
    {"latex", L"ts-latex.dll", "tree_sitter_latex"},
    {"typst", L"ts-typst.dll", "tree_sitter_typst"},
    {"rst", L"ts-rst.dll", "tree_sitter_rst"},
    {"mermaid", L"ts-mermaid.dll", "tree_sitter_mermaid"},
    {"org", L"ts-org.dll", "tree_sitter_org"},
    {"djot", L"ts-djot.dll", "tree_sitter_djot"},
    {"dot", L"ts-dot.dll", "tree_sitter_dot"},
    {"bibtex", L"ts-bibtex.dll", "tree_sitter_bibtex"},
    {"json", L"ts-json.dll", "tree_sitter_json"},
    {"yaml", L"ts-yaml.dll", "tree_sitter_yaml"},
    {"toml", L"ts-toml.dll", "tree_sitter_toml"},
    {"sql", L"ts-sql.dll", "tree_sitter_sql"},
    {"properties", L"ts-properties.dll", "tree_sitter_properties"},
    {"csv", L"ts-csv.dll", "tree_sitter_csv"},
    {"diff", L"ts-diff.dll", "tree_sitter_diff"},
    {"hcl", L"ts-hcl.dll", "tree_sitter_hcl"},
    {"json5", L"ts-json5.dll", "tree_sitter_json5"},
    {"nginx", L"ts-nginx.dll", "tree_sitter_nginx"},
    {"rego", L"ts-rego.dll", "tree_sitter_rego"},
    {"starlark", L"ts-starlark.dll", "tree_sitter_starlark"},
    {"kdl", L"ts-kdl.dll", "tree_sitter_kdl"},
    {"cue", L"ts-cue.dll", "tree_sitter_cue"},
    {"dhall", L"ts-dhall.dll", "tree_sitter_dhall"},
    {"jsonnet", L"ts-jsonnet.dll", "tree_sitter_jsonnet"},
    {"editorconfig", L"ts-editorconfig.dll", "tree_sitter_editorconfig"},
    {"gitcommit", L"ts-gitcommit.dll", "tree_sitter_gitcommit"},
    {"gitignore", L"ts-gitignore.dll", "tree_sitter_gitignore"},
    {"http", L"ts-http.dll", "tree_sitter_http"},
    {"hurl", L"ts-hurl.dll", "tree_sitter_hurl"},
    {"regex", L"ts-regex.dll", "tree_sitter_regex"},
    {"hjson", L"ts-hjson.dll", "tree_sitter_hjson"},
    {"nickel", L"ts-nickel.dll", "tree_sitter_nickel"},
    {"make", L"ts-make.dll", "tree_sitter_make"},
    {"just", L"ts-just.dll", "tree_sitter_just"},
    {"cmake", L"ts-cmake.dll", "tree_sitter_cmake"},
    {"meson", L"ts-meson.dll", "tree_sitter_meson"},
    {"dockerfile", L"ts-dockerfile.dll", "tree_sitter_dockerfile"},
    {"proto", L"ts-proto.dll", "tree_sitter_proto"},
    {"glsl", L"ts-glsl.dll", "tree_sitter_glsl"},
    {"wgsl", L"ts-wgsl.dll", "tree_sitter_wgsl"},
    {"hlsl", L"ts-hlsl.dll", "tree_sitter_hlsl"},
    {"verilog", L"ts-verilog.dll", "tree_sitter_verilog"},
    {"systemverilog", L"ts-systemverilog.dll", "tree_sitter_systemverilog"},
    {"vhdl", L"ts-vhdl.dll", "tree_sitter_vhdl"},
    {"query", L"ts-query.dll", "tree_sitter_query"},
    {"tcl", L"ts-tcl.dll", "tree_sitter_tcl"},
    {"awk", L"ts-awk.dll", "tree_sitter_awk"},
    {"fish", L"ts-fish.dll", "tree_sitter_fish"},
    {"cuda", L"ts-cuda.dll", "tree_sitter_cuda"},
    {"llvm", L"ts-llvm.dll", "tree_sitter_llvm"},
    {"asm", L"ts-asm.dll", "tree_sitter_asm"},
    {"promql", L"ts-promql.dll", "tree_sitter_promql"},
    {"mlir", L"ts-mlir.dll", "tree_sitter_mlir"},
    {"nasm", L"ts-nasm.dll", "tree_sitter_nasm"},
    {"smali", L"ts-smali.dll", "tree_sitter_smali"},
    {"blade", L"ts-blade.dll", "tree_sitter_blade"},
    {"embedded_template", L"ts-embedded_template.dll", "tree_sitter_embedded_template"},
    {"razor", L"ts-razor.dll", "tree_sitter_razor"},
    {"slim", L"ts-slim.dll", "tree_sitter_slim"},
    {"jq", L"ts-jq.dll", "tree_sitter_jq"},
    {"sparql", L"ts-sparql.dll", "tree_sitter_sparql"},
    {"prql", L"ts-prql.dll", "tree_sitter_prql"},
    {"bicep", L"ts-bicep.dll", "tree_sitter_bicep"},
    {"capnp", L"ts-capnp.dll", "tree_sitter_capnp"},
    {"thrift", L"ts-thrift.dll", "tree_sitter_thrift"},
    {"prisma", L"ts-prisma.dll", "tree_sitter_prisma"},
    {"pkl", L"ts-pkl.dll", "tree_sitter_pkl"},
    {"vala", L"ts-vala.dll", "tree_sitter_vala"},
    {"ninja", L"ts-ninja.dll", "tree_sitter_ninja"},
    {"git_config", L"ts-git_config.dll", "tree_sitter_git_config"},
    {"gitattributes", L"ts-gitattributes.dll", "tree_sitter_gitattributes"},
    {"git_rebase", L"ts-git_rebase.dll", "tree_sitter_git_rebase"},
    {"purescript", L"ts-purescript.dll", "tree_sitter_purescript"},
    {"idris", L"ts-idris.dll", "tree_sitter_idris"},
    {"c3", L"ts-c3.dll", "tree_sitter_c3"},
    {"smithy", L"ts-smithy.dll", "tree_sitter_smithy"},
    {"typespec", L"ts-typespec.dll", "tree_sitter_typespec"},
    {"hocon", L"ts-hocon.dll", "tree_sitter_hocon"},
    {"textproto", L"ts-textproto.dll", "tree_sitter_textproto"},
    {"ron", L"ts-ron.dll", "tree_sitter_ron"},
    {"ledger", L"ts-ledger.dll", "tree_sitter_ledger"},
    {"beancount", L"ts-beancount.dll", "tree_sitter_beancount"},
    {"elvish", L"ts-elvish.dll", "tree_sitter_elvish"},
    {"slint", L"ts-slint.dll", "tree_sitter_slint"},
    {"groq", L"ts-groq.dll", "tree_sitter_groq"},
    {"vrl", L"ts-vrl.dll", "tree_sitter_vrl"},
    {"ql", L"ts-ql.dll", "tree_sitter_ql"},
    {"gdshader", L"ts-gdshader.dll", "tree_sitter_gdshader"},
    {"ispc", L"ts-ispc.dll", "tree_sitter_ispc"},
    {"caddy", L"ts-caddy.dll", "tree_sitter_caddy"},
    {"gn", L"ts-gn.dll", "tree_sitter_gn"},
    {"vento", L"ts-vento.dll", "tree_sitter_vento"},
    {"hack", L"ts-hack.dll", "tree_sitter_hack"},
    {"hare", L"ts-hare.dll", "tree_sitter_hare"},
    {"inko", L"ts-inko.dll", "tree_sitter_inko"},
    {"pony", L"ts-pony.dll", "tree_sitter_pony"},
    {"roc", L"ts-roc.dll", "tree_sitter_roc"},
    {"wing", L"ts-wing.dll", "tree_sitter_wing"},
    {"fennel", L"ts-fennel.dll", "tree_sitter_fennel"},
    {"eex", L"ts-eex.dll", "tree_sitter_eex"},
    {"glimmer", L"ts-glimmer.dll", "tree_sitter_glimmer"},
    {"htmldjango", L"ts-htmldjango.dll", "tree_sitter_htmldjango"},
    {"gotmpl", L"ts-gotmpl.dll", "tree_sitter_gotmpl"},
    {"vimdoc", L"ts-vimdoc.dll", "tree_sitter_vimdoc"},
    {"rnoweb", L"ts-rnoweb.dll", "tree_sitter_rnoweb"},
    {"gomod", L"ts-gomod.dll", "tree_sitter_gomod"},
    {"gowork", L"ts-gowork.dll", "tree_sitter_gowork"},
    {"gosum", L"ts-gosum.dll", "tree_sitter_gosum"},
    {"puppet", L"ts-puppet.dll", "tree_sitter_puppet"},
    {"zsh", L"ts-zsh.dll", "tree_sitter_zsh"},
    {"kconfig", L"ts-kconfig.dll", "tree_sitter_kconfig"},
    {"circom", L"ts-circom.dll", "tree_sitter_circom"},
    {"arduino", L"ts-arduino.dll", "tree_sitter_arduino"},
    {"bitbake", L"ts-bitbake.dll", "tree_sitter_bitbake"},
    {"devicetree", L"ts-devicetree.dll", "tree_sitter_devicetree"},
    {"fidl", L"ts-fidl.dll", "tree_sitter_fidl"},
    {"idl", L"ts-idl.dll", "tree_sitter_idl"},
    {"janet_simple", L"ts-janet_simple.dll", "tree_sitter_janet_simple"},
    {"kcl", L"ts-kcl.dll", "tree_sitter_kcl"},
    {"linkerscript", L"ts-linkerscript.dll", "tree_sitter_linkerscript"},
    {"rbs", L"ts-rbs.dll", "tree_sitter_rbs"},
    {"slang", L"ts-slang.dll", "tree_sitter_slang"},
    {"sourcepawn", L"ts-sourcepawn.dll", "tree_sitter_sourcepawn"},
    {"squirrel", L"ts-squirrel.dll", "tree_sitter_squirrel"},
    {"sproto", L"ts-sproto.dll", "tree_sitter_sproto"},
    {"ssh_config", L"ts-ssh_config.dll", "tree_sitter_ssh_config"},
    {"systemtap", L"ts-systemtap.dll", "tree_sitter_systemtap"},
    {"tiger", L"ts-tiger.dll", "tree_sitter_tiger"},
    {"vhs", L"ts-vhs.dll", "tree_sitter_vhs"},
    {"xresources", L"ts-xresources.dll", "tree_sitter_xresources"},
    {"robots_txt", L"ts-robots_txt.dll", "tree_sitter_robots_txt"},
    {"desktop", L"ts-desktop.dll", "tree_sitter_desktop"},
    {"authzed", L"ts-authzed.dll", "tree_sitter_authzed"},
    {"bass", L"ts-bass.dll", "tree_sitter_bass"},
    {"brightscript", L"ts-brightscript.dll", "tree_sitter_brightscript"},
    {"cairo", L"ts-cairo.dll", "tree_sitter_cairo"},
    {"bpftrace", L"ts-bpftrace.dll", "tree_sitter_bpftrace"},
    {"cooklang", L"ts-cooklang.dll", "tree_sitter_cooklang"},
    {"corn", L"ts-corn.dll", "tree_sitter_corn"},
    {"faust", L"ts-faust.dll", "tree_sitter_faust"},
    {"firrtl", L"ts-firrtl.dll", "tree_sitter_firrtl"},
    {"gap", L"ts-gap.dll", "tree_sitter_gap"},
    {"gnuplot", L"ts-gnuplot.dll", "tree_sitter_gnuplot"},
    {"goctl", L"ts-goctl.dll", "tree_sitter_goctl"},
    {"godot_resource", L"ts-godot_resource.dll", "tree_sitter_godot_resource"},
    {"gren", L"ts-gren.dll", "tree_sitter_gren"},
    {"hyprlang", L"ts-hyprlang.dll", "tree_sitter_hyprlang"},
    {"kos", L"ts-kos.dll", "tree_sitter_kos"},
    {"liquidsoap", L"ts-liquidsoap.dll", "tree_sitter_liquidsoap"},
    {"nqc", L"ts-nqc.dll", "tree_sitter_nqc"},
    {"rasi", L"ts-rasi.dll", "tree_sitter_rasi"},
    {"requirements", L"ts-requirements.dll", "tree_sitter_requirements"},
    {"robot", L"ts-robot.dll", "tree_sitter_robot"},
    {"typoscript", L"ts-typoscript.dll", "tree_sitter_typoscript"},
    {"wgsl_bevy", L"ts-wgsl_bevy.dll", "tree_sitter_wgsl_bevy"},
    {"qmldir", L"ts-qmldir.dll", "tree_sitter_qmldir"},
    {"agda", L"ts-agda.dll", "tree_sitter_agda"},
    {"angular", L"ts-angular.dll", "tree_sitter_angular"},
    {"apex", L"ts-apex.dll", "tree_sitter_apex"},
    {"bp", L"ts-bp.dll", "tree_sitter_bp"},
    {"chatito", L"ts-chatito.dll", "tree_sitter_chatito"},
    {"comment", L"ts-comment.dll", "tree_sitter_comment"},
    {"cpon", L"ts-cpon.dll", "tree_sitter_cpon"},
    {"disassembly", L"ts-disassembly.dll", "tree_sitter_disassembly"},
    {"doxygen", L"ts-doxygen.dll", "tree_sitter_doxygen"},
    {"dtd", L"ts-dtd.dll", "tree_sitter_dtd"},
    {"earthfile", L"ts-earthfile.dll", "tree_sitter_earthfile"},
    {"ebnf", L"ts-ebnf.dll", "tree_sitter_ebnf"},
    {"eds", L"ts-eds.dll", "tree_sitter_eds"},
    {"elsa", L"ts-elsa.dll", "tree_sitter_elsa"},
    {"enforce", L"ts-enforce.dll", "tree_sitter_enforce"},
    {"facility", L"ts-facility.dll", "tree_sitter_facility"},
    {"foam", L"ts-foam.dll", "tree_sitter_foam"},
    {"forth", L"ts-forth.dll", "tree_sitter_forth"},
    {"fsh", L"ts-fsh.dll", "tree_sitter_fsh"},
    {"func", L"ts-func.dll", "tree_sitter_func"},
    {"gaptst", L"ts-gaptst.dll", "tree_sitter_gaptst"},
    {"glimmer_javascript", L"ts-glimmer_javascript.dll", "tree_sitter_glimmer_javascript"},
    {"glimmer_typescript", L"ts-glimmer_typescript.dll", "tree_sitter_glimmer_typescript"},
    {"gpg", L"ts-gpg.dll", "tree_sitter_gpg"},
    {"gstlaunch", L"ts-gstlaunch.dll", "tree_sitter_gstlaunch"},
    {"haskell_persistent", L"ts-haskell_persistent.dll", "tree_sitter_haskell_persistent"},
    {"heex", L"ts-heex.dll", "tree_sitter_heex"},
    {"helm", L"ts-helm.dll", "tree_sitter_helm"},
    {"hoon", L"ts-hoon.dll", "tree_sitter_hoon"},
    {"ini", L"ts-ini.dll", "tree_sitter_ini"},
    {"javadoc", L"ts-javadoc.dll", "tree_sitter_javadoc"},
    {"jinja_inline", L"ts-jinja_inline.dll", "tree_sitter_jinja_inline"},
    {"jjdescription", L"ts-jjdescription.dll", "tree_sitter_jjdescription"},
    {"kitty", L"ts-kitty.dll", "tree_sitter_kitty"},
    {"koto", L"ts-koto.dll", "tree_sitter_koto"},
    {"kusto", L"ts-kusto.dll", "tree_sitter_kusto"},
    {"lalrpop", L"ts-lalrpop.dll", "tree_sitter_lalrpop"},
    {"leo", L"ts-leo.dll", "tree_sitter_leo"},
    {"luadoc", L"ts-luadoc.dll", "tree_sitter_luadoc"},
    {"luap", L"ts-luap.dll", "tree_sitter_luap"},
    {"luau", L"ts-luau.dll", "tree_sitter_luau"},
    {"m68k", L"ts-m68k.dll", "tree_sitter_m68k"},
    {"markdown_inline", L"ts-markdown_inline.dll", "tree_sitter_markdown_inline"},
    {"menhir", L"ts-menhir.dll", "tree_sitter_menhir"},
    {"nim_format_string", L"ts-nim_format_string.dll", "tree_sitter_nim_format_string"},
    {"nu", L"ts-nu.dll", "tree_sitter_nu"},
    {"objdump", L"ts-objdump.dll", "tree_sitter_objdump"},
    {"ocaml_interface", L"ts-ocaml_interface.dll", "tree_sitter_ocaml_interface"},
    {"ocamllex", L"ts-ocamllex.dll", "tree_sitter_ocamllex"},
    {"passwd", L"ts-passwd.dll", "tree_sitter_passwd"},
    {"pem", L"ts-pem.dll", "tree_sitter_pem"},
    {"php_only", L"ts-php_only.dll", "tree_sitter_php_only"},
    {"phpdoc", L"ts-phpdoc.dll", "tree_sitter_phpdoc"},
    {"pioasm", L"ts-pioasm.dll", "tree_sitter_pioasm"},
    {"po", L"ts-po.dll", "tree_sitter_po"},
    {"poe_filter", L"ts-poe_filter.dll", "tree_sitter_poe_filter"},
    {"printf", L"ts-printf.dll", "tree_sitter_printf"},
    {"psv", L"ts-psv.dll", "tree_sitter_psv"},
    {"pymanifest", L"ts-pymanifest.dll", "tree_sitter_pymanifest"},
    {"ralph", L"ts-ralph.dll", "tree_sitter_ralph"},
    {"re2c", L"ts-re2c.dll", "tree_sitter_re2c"},
    {"readline", L"ts-readline.dll", "tree_sitter_readline"},
    {"rifleconf", L"ts-rifleconf.dll", "tree_sitter_rifleconf"},
    {"runescript", L"ts-runescript.dll", "tree_sitter_runescript"},
    {"scfg", L"ts-scfg.dll", "tree_sitter_scfg"},
    {"scheme", L"ts-scheme.dll", "tree_sitter_scheme"},
    {"sflog", L"ts-sflog.dll", "tree_sitter_sflog"},
    {"snakemake", L"ts-snakemake.dll", "tree_sitter_snakemake"},
    {"snl", L"ts-snl.dll", "tree_sitter_snl"},
    {"soql", L"ts-soql.dll", "tree_sitter_soql"},
    {"sosl", L"ts-sosl.dll", "tree_sitter_sosl"},
    {"strace", L"ts-strace.dll", "tree_sitter_strace"},
    {"styled", L"ts-styled.dll", "tree_sitter_styled"},
    {"supercollider", L"ts-supercollider.dll", "tree_sitter_supercollider"},
    {"superhtml", L"ts-superhtml.dll", "tree_sitter_superhtml"},
    {"surface", L"ts-surface.dll", "tree_sitter_surface"},
    {"sway", L"ts-sway.dll", "tree_sitter_sway"},
    {"sxhkdrc", L"ts-sxhkdrc.dll", "tree_sitter_sxhkdrc"},
    {"t32", L"ts-t32.dll", "tree_sitter_t32"},
    {"tablegen", L"ts-tablegen.dll", "tree_sitter_tablegen"},
    {"tact", L"ts-tact.dll", "tree_sitter_tact"},
    {"teal", L"ts-teal.dll", "tree_sitter_teal"},
    {"templ", L"ts-templ.dll", "tree_sitter_templ"},
    {"tera", L"ts-tera.dll", "tree_sitter_tera"},
    {"terraform", L"ts-terraform.dll", "tree_sitter_terraform"},
    {"tlaplus", L"ts-tlaplus.dll", "tree_sitter_tlaplus"},
    {"todotxt", L"ts-todotxt.dll", "tree_sitter_todotxt"},
    {"tsv", L"ts-tsv.dll", "tree_sitter_tsv"},
    {"tsx", L"ts-tsx.dll", "tree_sitter_tsx"},
    {"turtle", L"ts-turtle.dll", "tree_sitter_turtle"},
    {"udev", L"ts-udev.dll", "tree_sitter_udev"},
    {"ungrammar", L"ts-ungrammar.dll", "tree_sitter_ungrammar"},
    {"unison", L"ts-unison.dll", "tree_sitter_unison"},
    {"usd", L"ts-usd.dll", "tree_sitter_usd"},
    {"uxntal", L"ts-uxntal.dll", "tree_sitter_uxntal"},
    {"wit", L"ts-wit.dll", "tree_sitter_wit"},
    {"wxml", L"ts-wxml.dll", "tree_sitter_wxml"},
    {"xcompose", L"ts-xcompose.dll", "tree_sitter_xcompose"},
    {"yang", L"ts-yang.dll", "tree_sitter_yang"},
    {"yuck", L"ts-yuck.dll", "tree_sitter_yuck"},
    {"ziggy", L"ts-ziggy.dll", "tree_sitter_ziggy"},
    {"ziggy_schema", L"ts-ziggy_schema.dll", "tree_sitter_ziggy_schema"},
};

const int g_nTsLangCount = (int)(sizeof(g_tsLangs) / sizeof(g_tsLangs[0]));

typedef const TSLanguage* (*PFN_TS_LANGUAGE)(void);

std::mutex        g_mutex;
const TSLanguage* g_pLoaded[g_nTsLangCount] = {NULL};
bool              g_bTried[g_nTsLangCount] = {false};

std::wstring ExeDir()
{
    wchar_t szPath[MAX_PATH] = {0};
    ::GetModuleFileNameW(NULL, szPath, MAX_PATH);
    std::wstring strPath = szPath;
    const size_t nSlash = strPath.find_last_of(L"\\/");
    if (nSlash != std::wstring::npos)
        strPath = strPath.substr(0, nSlash);
    return strPath;
}

int IndexOf(const char* pszName)
{
    if (!pszName || !*pszName)
        return -1;
    for (int i = 0; i < g_nTsLangCount; i++)
    {
        if (strcmp(g_tsLangs[i].pszName, pszName) == 0)
            return i;
    }
    return -1;
}

// 语法注册表里写的是 Windows 文件名 ts-<name>.dll；Linux/macOS 下同样的
// target 产物是 ts-<name>.so（CMake 设了 PREFIX ""，只有后缀随平台变）。
// 不改生成脚本的表，加载时按平台替换后缀即可，322 条数据保持单一来源。
static std::wstring PlatformDllName(const std::wstring &strName)
{
#ifdef _WIN32
    return strName;
#else
    const std::wstring oldExt = L".dll";
    if (strName.size() >= oldExt.size() &&
        strName.compare(strName.size() - oldExt.size(), oldExt.size(), oldExt) == 0)
        return strName.substr(0, strName.size() - oldExt.size()) + L".so";
    return strName;
#endif
}

// 只在持锁状态下调用
const TSLanguage* LoadAt(int nIndex)
{
    const std::wstring strDir = ExeDir();
    const std::wstring strName = PlatformDllName(g_tsLangs[nIndex].pszDll);
#ifdef _WIN32
    const std::wstring strSep = L"\\";
#else
    const std::wstring strSep = L"/";
#endif

    // 先找 grammars 子目录，再退回 exe 同目录（方便调试时直接把库丢在 bin 下）
    const std::wstring arrPaths[2] = {strDir + strSep + L"grammars" + strSep + strName,
                                      strDir + strSep + strName};

    HMODULE hMod = NULL;
    for (int i = 0; i < 2 && !hMod; i++)
        hMod = ::LoadLibraryW(arrPaths[i].c_str());

    if (!hMod)
    {
        OutputDebugStringW(L"[tree-sitter] 语法 dll 未找到: ");
        OutputDebugStringW(strName.c_str());
        OutputDebugStringW(L"（该语言降级为纯文本）\n");
        return NULL;
    }

    PFN_TS_LANGUAGE pfn =
        (PFN_TS_LANGUAGE)(void*)::GetProcAddress(hMod, g_tsLangs[nIndex].pszFunc);
    if (!pfn)
    {
        OutputDebugStringA("[tree-sitter] 语法 dll 缺少入口函数: ");
        OutputDebugStringA(g_tsLangs[nIndex].pszFunc);
        OutputDebugStringA("\n");
        return NULL;
    }

    // 故意不 FreeLibrary：TSLanguage* 会被 parser / query 长期引用
    return pfn();
}
} // namespace

const TSLanguage* TsFindLanguage(const char* pszName)
{
    const int nIndex = IndexOf(pszName);
    if (nIndex < 0)
        return NULL;

    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_bTried[nIndex])
    {
        g_bTried[nIndex] = true;
        g_pLoaded[nIndex] = LoadAt(nIndex);
    }
    return g_pLoaded[nIndex];
}

bool TsIsLanguageAvailable(const char* pszName)
{
    return TsFindLanguage(pszName) != NULL;
}

const char* TsFindQuery(const char* pszName)
{
    if (!pszName || !*pszName)
        return NULL;
    for (int i = 0; i < g_nTsQueryCount; i++)
    {
        if (strcmp(g_tsQueries[i].pszLang, pszName) == 0)
            return g_tsQueries[i].pszQuery;
    }
    return NULL;
}

int TsGetLanguageCount()
{
    return g_nTsLangCount;
}

const char* TsGetLanguageName(int nIndex)
{
    if (nIndex < 0 || nIndex >= g_nTsLangCount)
        return NULL;
    return g_tsLangs[nIndex].pszName;
}
