#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
语言表同步工具：一处定义，生成到 6 个地方。

改语言清单时只改本文件顶部的 LANGS，然后运行：
    python tools/sync_languages.py

它会更新：
    1. src/LangDef.cpp            语言表（名称/扩展名/注释符/自动缩进）
    2. uires/smenu/menu_language.xml  语言菜单（id = 5000 + 下标，顺序必须与表一致）
    3. src/ids.h                  LANG_MENU_COUNT
    4. src/ts/TsLanguages.cpp     语法 dll 注册表（dll 名 + 入口函数名）
    5. CMakeLists.txt             TS_GRAMMARS（要编译哪些语法 dll）
    6. tools/gen_ts_queries.py    LANGS（要内嵌哪些 highlights.scm）

语法名（第 1 列）必须与 third_party/grammars/tree-sitter-<名字>/ 对应；
dll 名固定 ts-<名字>.dll，入口函数固定 tree_sitter_<名字，连字符变下划线>。
"""

import re

# (tree-sitter 语法名, 菜单显示名, 扩展名, 特殊文件名, 行注释, 块注释起, 块注释止, 自动缩进, 菜单分组)
# 语法名为 None 表示纯文本；最后一列分组号是旧版按类别分组的遗留字段，
# 现在菜单按显示名首字母 A~Z 生成，分组号不再参与。
LANGS = [
    (None,          "纯文本",           "",                                          "",                     None,  None,     None,   False, 0),
    # ---- 1 C 家族 / 系统 ----
    ("c",           "C",                ".c",                                        "",                     "//",  "/*",     "*/",   True,  1),
    ("cpp",         "C++",              ".cpp;.hpp;.cc;.cxx;.h;.hh;.hxx;.ipp",  "",                     "//",  "/*",     "*/",   True,  1),
    ("c-sharp",     "C#",               ".cs",                                       "",                     "//",  "/*",     "*/",   True,  1),
    ("objc",        "Objective-C",      ".m;.mm",                                    "",                     "//",  "/*",     "*/",   True,  1),
    ("java",        "Java",             ".java",                                     "",                     "//",  "/*",     "*/",   True,  1),
    ("kotlin",      "Kotlin",           ".kt;.kts",                                  "",                     "//",  "/*",     "*/",   True,  1),
    ("scala",       "Scala",            ".scala;.sc",                                "",                     "//",  "/*",     "*/",   True,  1),
    ("swift",       "Swift",            ".swift",                                    "",                     "//",  "/*",     "*/",   True,  1),
    ("go",          "Go",               ".go",                                       "",                     "//",  "/*",     "*/",   True,  1),
    ("rust",        "Rust",             ".rs",                                       "",                     "//",  "/*",     "*/",   True,  1),
    ("zig",         "Zig",              ".zig",                                      "",                     "//",  None,     None,   True,  1),
    ("fsharp",      "F#",               ".fs;.fsi;.fsx;.fsscript",                   "",                     "//",  "(*",     "*)",   True,  1),
    # ---- 2 脚本 / 动态 ----
    ("javascript",  "JavaScript",       ".js;.jsx;.mjs;.cjs",                        "",                     "//",  "/*",     "*/",   True,  2),
    ("typescript",  "TypeScript",       ".ts;.tsx;.mts;.cts",                        "",                     "//",  "/*",     "*/",   True,  2),
    ("python",      "Python",           ".py;.pyw;.pyi",                             "",                     "#",   None,     None,   True,  2),
    ("ruby",        "Ruby",             ".rb;.rake",                                 "gemfile;rakefile",     "#",   "=begin", "=end", True,  2),
    ("php",         "PHP",              ".php;.phtml",                               "",                     "//",  "/*",     "*/",   True,  2),
    ("lua",         "Lua",              ".lua",                                      "",                     "--",  "--[[",   "]]",   True,  2),
    ("powershell",  "PowerShell",       ".ps1;.psm1;.psd1",                          "",                     "#",   "<#",     "#>",   True,  2),
    ("bash",        "Shell (Bash)",     ".sh;.bash",                            "",                     "#",   None,     None,   True,  2),
    ("perl",        "Perl",             ".pl;.pm;.t;.pod",                           "",                     "#",   None,     None,   True,  2),
    ("r",           "R",                ".r;.rmd;.rdata",                            ".rprofile",            "#",   None,     None,   True,  2),
    ("dart",        "Dart",             ".dart",                                     "",                     "//",  "/*",     "*/",   True,  2),
    ("groovy",      "Groovy",           ".groovy;.gvy;.gradle",                      "build.gradle;settings.gradle", "//", "/*", "*/", True, 2),
    # ---- 3 函数式 / Lisp ----
    ("haskell",     "Haskell",          ".hs;.lhs",                                  "",                     "--",  "{-",     "-}",   True,  3),
    ("ocaml",       "OCaml",            ".ml;.mli",                                  "",                     None,  "(*",     "*)",   True,  3),
    ("julia",       "Julia",            ".jl",                                       "",                     "#",   "#=",     "=#",   True,  3),
    ("clojure",     "Clojure",          ".clj;.cljs;.cljc;.edn",                     "deps.edn;project.clj", ";",   None,     None,   True,  3),
    ("elixir",      "Elixir",           ".ex;.exs;.heex",                            "mix.exs",              "#",   None,     None,   True,  3),
    ("erlang",      "Erlang",           ".erl;.hrl;.escript",                        "",                     "%",   None,     None,   True,  3),
    ("elm",         "Elm",              ".elm",                                      "",                     "--",  "{-",     "-}",   True,  3),
    ("gleam",       "Gleam",            ".gleam",                                    "gleam.toml",           "//",  None,     None,   True,  3),
    ("rescript",    "ReScript",         ".res;.resi",                                "",                     "//",  "/*",     "*/",   True,  3),
    ("commonlisp",  "Common Lisp",      ".lisp;.lsp;.cl;.asd",                       "",                     ";",   "#|",     "|#",   True,  3),
    ("racket",      "Racket",           ".rkt;.rktl;.rktd;.scrbl",                   "",                     ";",   "#|",     "|#",   True,  3),
    ("nix",         "Nix",              ".nix",                                      "flake.nix;default.nix;shell.nix", "#", "/*",   "*/",   True,  3),
    # ---- 4 其它语言 ----
    ("nim",         "Nim",              ".nim;.nims;.nimble",                        "",                     "#",   "#[",     "]#",   True,  4),
    ("d",           "D",                ".d;.di",                                    "",                     "//",  "/*",     "*/",   True,  4),
    ("ada",         "Ada",              ".adb;.ads;.ada",                            "",                     "--",  None,     None,   True,  4),
    ("fortran",     "Fortran",          ".f;.for;.f90;.f95;.f03;.f08",               "",                     "!",   None,     None,   True,  4),
    # .m 已被 Objective-C 占用（语言表按序匹配），另外给一个可识别的 .matlab
    ("matlab",      "MATLAB",           ".matlab",                                   "",                     "%",   "%{",     "%}",   True,  4),
    ("solidity",    "Solidity",         ".sol",                                      "",                     "//",  "/*",     "*/",   True,  4),
    ("gdscript",    "GDScript",         ".gd",                                       "project.godot",        "#",   None,     None,   True,  4),
    ("vim",         "Vim Script",       ".vim;.vimrc",                               "",                     '"',   None,     None,   False, 4),
    ("pascal",      "Pascal",           ".pas;.pp;.dpr;.lpr",                        "",                     "//",  "{",      "}",    True,  4),
    ("crystal",     "Crystal",          ".cr",                                       "shard.yml",            "#",   None,     None,   True,  4),
    # .v 已被 Verilog 占用，V 语言另给 .vlang，也可从菜单手动选
    ("v",           "V",                ".vlang;.vv",                                "",                     "//",  "/*",     "*/",   True,  4),
    ("odin",        "Odin",             ".odin",                                     "",                     "//",  "/*",     "*/",   True,  4),
    # ---- 5 Web / 前端 ----
    ("html",        "HTML",             ".html;.htm;.xhtml",                         "",                     None,  "<!--",   "-->",  True,  5),
    ("css",         "CSS",              ".css",                                      "",                     None,  "/*",     "*/",   True,  5),
    ("scss",        "SCSS",             ".scss;.sass",                               "",                     "//",  "/*",     "*/",   True,  5),
    ("less",        "Less",             ".less",                                     "",                     "//",  "/*",     "*/",   True,  5),
    ("vue",         "Vue",              ".vue",                                      "",                     None,  "<!--",   "-->",  True,  5),
    ("svelte",      "Svelte",           ".svelte",                                   "",                     None,  "<!--",   "-->",  True,  5),
    ("xml",         "XML",              ".xml;.xaml;.svg;.plist;.xsl",               "",                     None,  "<!--",   "-->",  True,  5),
    ("astro",       "Astro",            ".astro",                                    "",                     None,  "<!--",   "-->",  True,  5),
    ("jsdoc",       "JSDoc",            ".jsdoc",                                    "",                     None,  None,     None,   False, 5),
    ("graphql",     "GraphQL",          ".graphql;.gql;.graphqls",                   "",                     "#",   None,     None,   True,  5),
    ("markdown",    "Markdown",         ".md;.markdown;.mdown",                      "",                     None,  "<!--",   "-->",  False, 5),
    ("qmljs",       "QML / JS",         ".qml;.qmltypes",                            "",                     "//",  "/*",     "*/",   True,  5),
    # ---- 6 模板 / 文档 ----
    ("jinja",       "Jinja",            ".jinja;.jinja2;.j2",                        "",                     None,  "{#",     "#}",   True,  6),
    ("pug",         "Pug",              ".pug;.jade",                                "",                     "//",  None,     None,   True,  6),
    ("twig",        "Twig",             ".twig",                                     "",                     None,  "{#",     "#}",   True,  6),
    ("liquid",      "Liquid",           ".liquid",                                   "",                     None,  "{%",     "%}",   False, 6),
    ("latex",       "LaTeX",            ".tex;.sty;.cls;.dtx",                       "",                     "%",   None,     None,   False, 6),
    ("typst",       "Typst",            ".typ",                                      "",                     "//",  "/*",     "*/",   True,  6),
    ("rst",         "reStructuredText", ".rst;.rest",                                "",                     "..",  None,     None,   False, 6),
    ("mermaid",     "Mermaid",          ".mmd;.mermaid",                             "",                     "%%",  None,     None,   False, 6),
    ("org",         "Org",              ".org",                                      "",                     "#",   None,     None,   False, 6),
    ("djot",        "Djot",             ".djot;.dj",                                 "",                     None,  "{%",     "%}",   False, 6),
    ("dot",         "DOT / Graphviz",   ".dot;.gv",                                  "",                     "//",  "/*",     "*/",   True,  6),
    ("bibtex",      "BibTeX",           ".bib",                                      "",                     "%",   None,     None,   False, 6),
    # ---- 7 数据 / 配置 ----
    ("json",        "JSON",             ".json;.jsonc",                              "",                     None,  None,     None,   True,  7),
    ("yaml",        "YAML",             ".yml;.yaml",                                "",                     "#",   None,     None,   True,  7),
    ("toml",        "TOML",             ".toml",                                     "",                     "#",   None,     None,   True,  7),
    ("sql",         "SQL",              ".sql;.ddl;.dml",                            "",                     "--",  "/*",     "*/",   True,  7),
    ("properties",  "INI / 配置",       ".ini;.cfg;.conf;.properties",               "",                     ";",   None,     None,   False, 7),
    ("csv",         "CSV",              ".csv;.tsv",                                 "",                     None,  None,     None,   False, 7),
    ("diff",        "Diff / Patch",     ".diff;.patch",                              "",                     None,  None,     None,   False, 7),
    ("hcl",         "HCL / Terraform",  ".hcl;.tf;.tfvars",                          "",                     "#",   "/*",     "*/",   True,  7),
    ("json5",       "JSON5",            ".json5",                                    "",                     "//",  "/*",     "*/",   True,  7),
    ("nginx",       "Nginx",            ".nginx",                                    "nginx.conf",           "#",   None,     None,   False, 7),
    ("rego",        "Rego",             ".rego",                                     "",                     "#",   None,     None,   True,  7),
    ("starlark",    "Starlark",         ".star;.bzl",                                "build.bazel;workspace.bazel;module.bazel", "#", None, None, True, 7),
    # ---- 8 配置 / Git ----
    ("kdl",         "KDL",              ".kdl",                                      "",                     "//",  None,     None,   True,  8),
    ("cue",         "CUE",              ".cue",                                      "",                     "//",  "/*",     "*/",   True,  8),
    ("dhall",       "Dhall",            ".dhall",                                    "",                     "--",  "{-",     "-}",   True,  8),
    ("jsonnet",     "Jsonnet",          ".jsonnet;.libsonnet",                       "",                     "//",  "/*",     "*/",   True,  8),
    ("editorconfig", "EditorConfig",    "",                                          ".editorconfig",        "#",   None,     None,   False, 8),
    ("gitcommit",   "Git Commit",       ".gitcommit",                                "commit_editmsg;merge_msg;tag_editmsg", "#", None, None, False, 8),
    ("gitignore",   "Git Ignore",       "",                                          ".gitignore;.dockerignore;.npmignore;.eslintignore", "#", None, None, False, 8),
    ("http",        "HTTP",             ".http",                                     "",                     "#",   None,     None,   False, 8),
    ("hurl",        "Hurl",             ".hurl",                                     "",                     "#",   None,     None,   False, 8),
    ("regex",       "Regex",            ".regex",                                    "",                     None,  None,     None,   False, 8),
    ("hjson",       "HJSON",            ".hjson",                                    "",                     "#",   "/*",     "*/",   True,  8),
    ("nickel",      "Nickel",           ".ncl",                                      "",                     "#",   None,     None,   True,  8),
    # ---- 9 构建 / 硬件 ----
    ("make",        "Makefile",         ".mk",                                       "makefile;gnumakefile", "#",   None,     None,   True,  9),
    ("just",        "Just",             ".just",                                     "justfile;.justfile",   "#",   None,     None,   True,  9),
    ("cmake",       "CMake",            ".cmake",                                    "cmakelists.txt",       "#",   "#[[",    "]]",   True,  9),
    ("meson",       "Meson",            "",                                          "meson.build;meson_options.txt", "#", None, None, True, 9),
    ("dockerfile",  "Dockerfile",       ".dockerfile",                               "dockerfile",           "#",   None,     None,   True,  9),
    ("proto",       "Protocol Buffers", ".proto",                                    "",                     "//",  "/*",     "*/",   True,  9),
    ("glsl",        "GLSL",             ".glsl;.vert;.frag;.vs;.geom;.comp",         "",                     "//",  "/*",     "*/",   True,  9),
    ("wgsl",        "WGSL",             ".wgsl;.wgpu",                               "",                     "//",  "/*",     "*/",   True,  9),
    ("hlsl",        "HLSL",             ".hlsl;.hlsli;.fx;.fxh",                     "",                     "//",  "/*",     "*/",   True,  9),
    ("verilog",     "Verilog",          ".v;.vh;.vp",                               "",                     "//",  "/*",     "*/",   True,  9),
    ("systemverilog", "SystemVerilog",  ".sv;.svh;.vlog",                            "",                     "//",  "/*",     "*/",   True,  9),
    ("vhdl",        "VHDL",             ".vhd;.vhdl;.vho",                           "",                     "--",  None,     None,   True,  9),
    # ---- 10 底层 / 查询 ----
    ("query",       "TSQuery",          ".scm",                                      "",                     ";",   None,     None,   False, 10),
    ("tcl",         "Tcl",              ".tcl;.tk",                                  "",                     "#",   None,     None,   True,  10),
    ("awk",         "AWK",              ".awk;.gawk",                                "",                     "#",   None,     None,   True,  10),
    ("fish",        "Fish",             ".fish",                                     "",                     "#",   None,     None,   True,  10),
    ("cuda",        "CUDA",             ".cu;.cuh",                                  "",                     "//",  "/*",     "*/",   True,  10),
    ("llvm",        "LLVM IR",          ".ll",                                       "",                     ";",   None,     None,   False, 10),
    ("asm",         "Assembly",         ".asm;.s",                             "",                     ";",   None,     None,   False, 10),
    ("promql",      "PromQL",           ".promql;.prom",                             "",                     "#",   None,     None,   False, 10),
    ("mlir",        "MLIR",             ".mlir",                                     "",                     "//",  None,     None,   False, 10),
    ("nasm",        "NASM",             ".nasm;.nas",                                "",                     ";",   None,     None,   False, 10),
    ("smali",       "Smali",            ".smali",                                    "",                     "#",   None,     None,   True,  10),
    # ---- 11 模板 / 查询 ----
    ("blade",       "Blade",            ".blade",                                    "",                     None,  "{{--",   "--}}", True,  11),
    ("embedded_template", "ERB / EJS",  ".erb;.ejs",                              "",                     None,  "<%#",    "%>",   False, 11),
    ("razor",       "Razor",            ".razor;.cshtml",                            "",                     None,  "@*",     "*@",   True,  11),
    ("slim",        "Slim",             ".slim",                                     "",                     "/",   None,     None,   True,  11),
    ("jq",          "jq",               ".jq",                                       "",                     "#",   None,     None,   False, 11),
    ("sparql",      "SPARQL",           ".rq;.sparql",                               "",                     "#",   None,     None,   False, 11),
    ("prql",        "PRQL",             ".prql",                                     "",                     "#",   None,     None,   False, 11),
    # ---- 12 Schema / Git / 构建 ----
    ("bicep",       "Bicep",            ".bicep",                                    "",                     "//",  "/*",     "*/",   True,  12),
    ("capnp",       "Cap'n Proto",      ".capnp",                                    "",                     "#",   None,     None,   True,  12),
    ("thrift",      "Thrift",           ".thrift",                                   "",                     "//",  "/*",     "*/",   True,  12),
    ("prisma",      "Prisma",           ".prisma",                                   "",                     "//",  "/*",     "*/",   True,  12),
    ("pkl",         "Pkl",              ".pkl;.pcl",                                 "",                     "//",  "/*",     "*/",   True,  12),
    ("vala",        "Vala",             ".vala;.vapi",                               "",                     "//",  "/*",     "*/",   True,  12),
    ("ninja",       "Ninja",            ".ninja",                                    "build.ninja",          "#",   None,     None,   True,  12),
    ("git_config",  "Git Config",       "",                                          ".gitconfig;gitconfig", "#",   None,     None,   False, 12),
    ("gitattributes", "Git Attributes", "",                                          ".gitattributes",       "#",   None,     None,   False, 12),
    ("git_rebase",  "Git Rebase",       "",                                          "git-rebase-todo",      "#",   None,     None,   False, 12),
    # ---- 第六批（菜单已改按 A~Z 首字母索引，分组号仅保留字段结构） ----
    ("purescript",  "PureScript",       ".purs",                                     "",                     "--",  "{-",     "-}",   True,  1),
    ("idris",       "Idris",            ".idr;.lidr",                                "",                     "--",  "{-",     "-}",   True,  1),
    ("c3",          "C3",               ".c3;.c3i",                                  "",                     "//",  "/*",     "*/",   True,  1),
    ("smithy",      "Smithy",           ".smithy",                                   "",                     "//",  None,     None,   True,  1),
    ("typespec",    "TypeSpec",         ".tsp",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("hocon",       "HOCON",            ".hocon",                                    "",                     "#",   "/*",     "*/",   True,  1),
    ("textproto",   "TextProto",        ".textproto;.textpb",                        "",                     "#",   None,     None,   True,  1),
    ("ron",         "RON",              ".ron",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("ledger",      "Ledger",           ".ledger;.ldg",                              "",                     ";",   None,     None,   False, 1),
    ("beancount",   "Beancount",        ".beancount;.bean",                          "",                     ";",   None,     None,   False, 1),
    ("elvish",      "Elvish",           ".elv",                                      "",                     "#",   None,     None,   True,  1),
    ("slint",       "Slint",            ".slint",                                    "",                     "//",  "/*",     "*/",   True,  1),
    ("groq",        "GROQ",             ".groq",                                     "",                     "//",  None,     None,   False, 1),
    ("vrl",         "VRL",              ".vrl",                                      "",                     "#",   None,     None,   False, 1),
    ("ql",          "QL",               ".ql;.qll",                                  "",                     "//",  "/*",     "*/",   True,  1),
    ("gdshader",    "GDShader",         ".gdshader",                                 "",                     "//",  "/*",     "*/",   True,  1),
    ("ispc",        "ISPC",             ".ispc;.isph",                               "",                     "//",  "/*",     "*/",   True,  1),
    ("caddy",       "Caddyfile",        ".caddy",                                    "caddyfile",            "#",   None,     None,   False, 1),
    ("gn",          "GN",               ".gn;.gni",                                  "build.gn",             "#",   None,     None,   True,  1),
    ("vento",       "Vento",            ".vto",                                      "",                     None,  "{{#",    "#}}",  False, 1),
    # ---- 第七批 ----
    ("hack",        "Hack",             ".hack",                                     "",                     "//",  "/*",     "*/",   True,  1),
    ("hare",        "Hare",             ".ha",                                       "",                     "//",  "/*",     "*/",   True,  1),
    ("inko",        "Inko",             ".inko",                                     "",                     "#",   None,     None,   True,  1),
    ("pony",        "Pony",             ".pony",                                     "",                     "//",  "/*",     "*/",   True,  1),
    ("roc",         "Roc",              ".roc",                                      "",                     "#",   None,     None,   True,  1),
    ("wing",        "Wing",             ".w",                                        "",                     "//",  "/*",     "*/",   True,  1),
    ("fennel",      "Fennel",           ".fnl",                                      "",                     ";",   None,     None,   True,  1),
    ("eex",         "EEx",              ".eex",                                      "",                     None,  "<%#",    "%>",   False, 1),
    ("glimmer",     "Glimmer",          ".hbs;.handlebars;.gjs;.gts",                "",                     None,  "{{!--",  "--}}", False, 1),
    ("htmldjango",  "Django HTML",      ".django;.djhtml",                           "",                     None,  "<!--",   "-->",  False, 1),
    ("gotmpl",      "Go Template",      ".gotmpl;.tmpl",                             "",                     None,  "{{/*",   "*/}}", False, 1),
    ("vimdoc",      "Vimdoc",           ".vimdoc;.vimhelp",                          "",                     None,  None,     None,   False, 1),
    ("rnoweb",      "Rnoweb",           ".rnw;.rnoweb",                              "",                     None,  None,     None,   False, 1),
    ("gomod",       "Go Mod",           "",                                          "go.mod",               "//",  None,     None,   False, 1),
    ("gowork",      "Go Work",          "",                                          "go.work",              "//",  None,     None,   False, 1),
    ("gosum",       "Go Sum",           "",                                          "go.sum",               None,  None,     None,   False, 1),
    ("puppet",      "Puppet",           ".puppet",                                   "",                     "#",   None,     None,   True,  1),
    ("zsh",         "Zsh",              ".zsh",                                      "",                     "#",   None,     None,   True,  1),
    ("kconfig",     "Kconfig",          ".kconfig",                                  "kconfig",              "#",   None,     None,   False, 1),
    ("circom",      "Circom",           ".circom",                                   "",                     "//",  "/*",     "*/",   True,  1),
    # ---- 第八批 ----
    ("arduino",     "Arduino",          ".ino",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("bitbake",     "BitBake",          ".bb;.bbappend;.bbclass",                    "",                     "#",   None,     None,   True,  1),
    ("devicetree",  "DeviceTree",       ".dts;.dtsi;.dtso",                          "",                     "//",  "/*",     "*/",   True,  1),
    ("fidl",        "FIDL",             ".fidl",                                     "",                     "//",  "/*",     "*/",   True,  1),
    ("idl",         "IDL",              ".idl;.webidl",                              "",                     "//",  "/*",     "*/",   True,  1),
    ("janet_simple","Janet",            ".janet",                                    "",                     "#",   None,     None,   True,  1),
    ("kcl",         "KCL",              ".kcl",                                      "",                     "#",   None,     None,   True,  1),
    ("linkerscript","Linker Script",    ".ld;.lds",                                  "",                     None,  "/*",     "*/",   False, 1),
    ("rbs",         "RBS",              ".rbs",                                      "",                     "#",   None,     None,   True,  1),
    ("slang",       "Slang",            ".slang",                                    "",                     "//",  "/*",     "*/",   True,  1),
    ("sourcepawn",  "SourcePawn",       ".sp",                                       "",                     "//",  "/*",     "*/",   True,  1),
    ("squirrel",    "Squirrel",         ".nut",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("sproto",      "Sproto",           ".sproto",                                   "",                     "#",   None,     None,   True,  1),
    ("ssh_config",  "SSH Config",       ".sshconfig",                                "ssh_config",           "#",   None,     None,   False, 1),
    ("systemtap",   "SystemTap",        ".stp",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("tiger",       "Tiger",            ".tig",                                      "",                     None,  "/*",     "*/",   True,  1),
    ("vhs",         "VHS",              ".tape",                                     "",                     "#",   None,     None,   False, 1),
    ("xresources",  "Xresources",       ".xresources",                               ".xresources",          "!",   None,     None,   False, 1),
    ("robots_txt",  "Robots.txt",       "",                                          "robots.txt",           "#",   None,     None,   False, 1),
    ("desktop",     "Desktop Entry",    ".desktop",                                  "",                     "#",   None,     None,   False, 1),
    # ---- 第九批 ----
    ("authzed",     "Authzed",          ".authzed;.zed",                             "",                     "//",  None,     None,   True,  1),
    ("bass",        "Bass",             ".bass",                                     "",                     ";",   None,     None,   False, 1),
    ("brightscript","BrightScript",     ".brs",                                      "",                     "'",   None,     None,   True,  1),
    ("cairo",       "Cairo",            ".cairo",                                    "",                     "//",  "/*",     "*/",   True,  1),
    ("bpftrace",    "bpftrace",         ".bt",                                       "",                     "//",  "/*",     "*/",   True,  1),
    ("cooklang",    "Cooklang",         ".cook",                                     "",                     "--",  None,     None,   False, 1),
    ("corn",        "Corn",             ".corn",                                     "",                     "#",   None,     None,   True,  1),
    ("faust",       "Faust",            ".dsp",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("firrtl",      "FIRRTL",           ".fir",                                      "",                     ";",   None,     None,   True,  1),
    ("gap",         "GAP",              ".g;.gi",                                    "",                     "#",   None,     None,   True,  1),
    ("gnuplot",     "Gnuplot",          ".gp;.gnu;.plt",                             "",                     "#",   None,     None,   True,  1),
    ("goctl",       "goctl",            ".api",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("godot_resource","Godot Resource", ".tres;.tscn",                               "",                     ";",   None,     None,   True,  1),
    ("gren",        "Gren",             ".gren",                                     "",                     "--",  "{-",     "-}",   True,  1),
    ("hyprlang",    "Hyprlang",         ".hypr",                                     "",                     "#",   None,     None,   False, 1),
    ("kos",         "Kos",              ".kos",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("liquidsoap",  "Liquidsoap",       ".liq",                                      "",                     "#",   None,     None,   True,  1),
    ("nqc",         "NQC",              ".nqc",                                      "",                     "//",  "/*",     "*/",   True,  1),
    ("rasi",        "Rasi",             ".rasi",                                     "",                     "#",   None,     None,   True,  1),
    ("requirements","Requirements",     "",                                          "requirements.txt",     "#",   None,     None,   False, 1),
    ("robot",       "Robot Framework",  ".robot;.resource",                          "",                     "#",   None,     None,   True,  1),
    ("typoscript",  "TypoScript",       ".typoscript",                               "",                     "#",   "/*",     "*/",   True,  1),
    ("wgsl_bevy",   "WGSL Bevy",        ".wgslb",                                   "",                     "//",  "/*",     "*/",   True,  1),
    ("qmldir",      "qmldir",           "",                                          "qmldir",               "#",   None,     None,   False, 1),
    # ---- 第十批：注册表剩余全部可编译语法（102 种） ----
    ("agda", "Agda", ".agda;.lagda", "", "--", None, None, True, 1),
    ("angular", "Angular", ".ng;.angular", "", None, "<!--", "-->", True, 1),
    ("apex", "Apex", ".apex;.trigger2", "", "//", "/*", "*/", True, 1),
    ("bp", "Blueprint", ".bp", "", "//", "/*", "*/", True, 1),
    ("chatito", "Chatito", ".chatito", "", "#", None, None, True, 1),
    ("comment", "Comment", ".comment", "", "#", None, None, True, 1),
    ("cpon", "CPON", ".cpon", "", "//", "/*", "*/", True, 1),
    ("disassembly", "Disassembly", ".disasm", "", "--", None, None, True, 1),
    ("doxygen", "Doxygen", ".dox", "", "//", "/*", "*/", True, 1),
    ("dtd", "DTD", ".dtd", "", None, "<!--", "-->", True, 1),
    ("earthfile", "Earthfile", ".earth", "Earthfile", "//", "/*", "*/", True, 1),
    ("ebnf", "EBNF", ".ebnf", "", "--", None, None, True, 1),
    ("eds", "EDS", ".eds", "", "#", None, None, True, 1),
    ("elsa", "Elsa", ".elsa", "", "//", "/*", "*/", True, 1),
    ("enforce", "Enforce", ".enforce", "", "//", "/*", "*/", True, 1),
    ("facility", "Facility", ".facility", "", "//", "/*", "*/", True, 1),
    ("foam", "FOAM", ".foam", "", "//", "/*", "*/", True, 1),
    ("forth", "Forth", ".fth;.forth", "", "--", None, None, True, 1),
    ("fsh", "FSH", ".fsh", "", "--", None, None, True, 1),
    ("func", "Func", ".func", "", "--", None, None, True, 1),
    ("gaptst", "GAP Test", ".gaptst", "", "#", None, None, True, 1),
    ("glimmer_javascript", "Glimmer JS", ".gjs2", "", "//", "/*", "*/", True, 1),
    ("glimmer_typescript", "Glimmer TS", ".gts2", "", "//", "/*", "*/", True, 1),
    ("gpg", "GPG Config", ".gpgconf", "gpg.conf", "#", None, None, True, 1),
    ("gstlaunch", "GStreamer Launch", ".gstlaunch", "", "--", None, None, True, 1),
    ("haskell_persistent", "Haskell Persistent", ".hspersistent", "", "--", None, None, True, 1),
    ("heex", "HEEx", ".heexx", "", None, "<!--", "-->", True, 1),
    ("helm", "Helm", ".helm", "", "//", "/*", "*/", True, 1),
    ("hoon", "Hoon", ".hoon", "", "//", "/*", "*/", True, 1),
    ("ini", "INI", ".ini2", "", "//", "/*", "*/", True, 1),
    ("javadoc", "Javadoc", ".javadoc", "", "//", "/*", "*/", True, 1),
    ("jinja_inline", "Jinja Inline", ".jinjai", "", None, "<!--", "-->", True, 1),
    ("jjdescription", "Jujutsu Description", ".jjdescription", "", "//", "/*", "*/", True, 1),
    ("kitty", "Kitty Config", ".kitty", "kitty.conf", "//", "/*", "*/", True, 1),
    ("koto", "Koto", ".koto", "", "--", None, None, True, 1),
    ("kusto", "Kusto", ".kusto;.kql", "", "//", "/*", "*/", True, 1),
    ("lalrpop", "LALRPOP", ".lalrpop", "", "--", None, None, True, 1),
    ("leo", "Leo", ".leo", "", "//", "/*", "*/", True, 1),
    ("luadoc", "LuaDoc", ".luadoc", "", "//", "/*", "*/", True, 1),
    ("luap", "LuaP", ".luap", "", "//", "/*", "*/", True, 1),
    ("luau", "Luau", ".luau", "", "//", "/*", "*/", True, 1),
    ("m68k", "M68k", ".m68k", "", "--", None, None, True, 1),
    ("markdown_inline", "Markdown Inline", ".mdinline", "", "//", "/*", "*/", True, 1),
    ("menhir", "Menhir", ".mly;.menhir", "", "--", None, None, True, 1),
    ("nim_format_string", "Nim Format String", ".nfs", "", "//", "/*", "*/", True, 1),
    ("nu", "Nu", ".nu", "", "//", "/*", "*/", True, 1),
    ("objdump", "Objdump", ".objdump", "", "//", "/*", "*/", True, 1),
    ("ocaml_interface", "OCaml Interface", ".ocamli", "", "//", "/*", "*/", True, 1),
    ("ocamllex", "OCamllex", ".mll", "", "//", "/*", "*/", True, 1),
    ("passwd", "Passwd", ".passwd", "passwd", "#", None, None, True, 1),
    ("pem", "PEM", ".pem", "", "//", "/*", "*/", True, 1),
    ("php_only", "PHP Only", ".phpo", "", None, "<!--", "-->", True, 1),
    ("phpdoc", "PHPDoc", ".phpdoc", "", "//", "/*", "*/", True, 1),
    ("pioasm", "PIO Assembly", ".pio;.pioasm", "", "//", "/*", "*/", True, 1),
    ("po", "PO", ".po", "", "#", None, None, True, 1),
    ("poe_filter", "PoE Filter", ".filter", "", "#", None, None, True, 1),
    ("printf", "Printf", ".printf", "", "#", None, None, True, 1),
    ("psv", "PSV", ".psv", "", "//", "/*", "*/", True, 1),
    ("pymanifest", "PyManifest", ".pymanifest", "MANIFEST.in", "//", "/*", "*/", True, 1),
    ("ralph", "Ralph", ".ralph", "", "//", "/*", "*/", True, 1),
    ("re2c", "re2c", ".re2c", "", "--", None, None, True, 1),
    ("readline", "Readline", ".inputrc", "inputrc", "//", "/*", "*/", True, 1),
    ("rifleconf", "rifle.conf", ".rifleconf", "rifle.conf", "//", "/*", "*/", True, 1),
    ("runescript", "RuneScript", ".runescript", "", "--", None, None, True, 1),
    ("scfg", "SCFG", ".scfg", "", "--", None, None, True, 1),
    ("scheme", "Scheme", ".scheme;.ss", "", "--", None, None, True, 1),
    ("sflog", "SF Log", ".sflog", "", "//", "/*", "*/", True, 1),
    ("snakemake", "Snakemake", ".smk", "Snakefile", "//", "/*", "*/", True, 1),
    ("snl", "SNL", ".snl", "", "--", None, None, True, 1),
    ("soql", "SOQL", ".soql", "", "//", "/*", "*/", True, 1),
    ("sosl", "SOSL", ".sosl", "", "//", "/*", "*/", True, 1),
    ("strace", "strace", ".strace", "", "//", "/*", "*/", True, 1),
    ("styled", "Styled", ".styled", "", "#", None, None, True, 1),
    ("supercollider", "SuperCollider", ".scd;.scly", "", "--", None, None, True, 1),
    ("superhtml", "SuperHTML", ".superhtml", "", None, "<!--", "-->", True, 1),
    ("surface", "Surface", ".surface", "", None, "<!--", "-->", True, 1),
    ("sway", "Sway", ".sw", "", "--", None, None, True, 1),
    ("sxhkdrc", "sxhkdrc", ".sxhkdrc", "sxhkdrc", "//", "/*", "*/", True, 1),
    ("t32", "T32", ".t32", "", "--", None, None, True, 1),
    ("tablegen", "TableGen", ".td", "", "--", None, None, True, 1),
    ("tact", "Tact", ".tact", "", "--", None, None, True, 1),
    ("teal", "Teal", ".tl", "", "--", None, None, True, 1),
    ("templ", "Templ", ".templ", "", "//", "/*", "*/", True, 1),
    ("tera", "Tera", ".tera", "", "//", "/*", "*/", True, 1),
    ("terraform", "Terraform", ".terraform", "", "//", "/*", "*/", True, 1),
    ("tlaplus", "TLA+", ".tla", "", "--", None, None, True, 1),
    ("todotxt", "Todo.txt", ".todotxt", "todo.txt", "#", None, None, True, 1),
    ("tsv", "TSV", ".tab", "", "#", None, None, True, 1),
    ("tsx", "TSX", ".mtsx", "", "//", "/*", "*/", True, 1),
    ("turtle", "Turtle", ".ttl", "", "//", "/*", "*/", True, 1),
    ("udev", "udev", ".udev;.rules", "", "//", "/*", "*/", True, 1),
    ("ungrammar", "Ungrammar", ".ungram", "", "--", None, None, True, 1),
    ("unison", "Unison", ".u", "", "--", None, None, True, 1),
    ("usd", "USD", ".usd;.usda", "", "//", "/*", "*/", True, 1),
    ("uxntal", "Uxntal", ".tal", "", "--", None, None, True, 1),
    ("wit", "WIT", ".wit", "", "--", None, None, True, 1),
    ("wxml", "WXML", ".wxml", "", None, "<!--", "-->", True, 1),
    ("xcompose", "XCompose", ".xcompose", "XCompose", "//", "/*", "*/", True, 1),
    ("yang", "YANG", ".yang", "", "//", "/*", "*/", True, 1),
    ("yuck", "Yuck", ".yuck", "", "--", None, None, True, 1),
    ("ziggy", "Ziggy", ".ziggy", "", "--", None, None, True, 1),
    ("ziggy_schema", "Ziggy Schema", ".ziggy-schema", "", "--", None, None, True, 1),

]


def cstr(x):
    if x is None:
        return "NULL"
    # 注释符里可能出现引号（Vim 的行注释就是一个 "），必须转义
    return '"%s"' % x.replace("\\", "\\\\").replace('"', '\\"')


def wstr(x):
    return "NULL" if not x else 'L"%s"' % x


def replace_block(path, start_marker, end_marker, new_text):
    src = open(path, encoding="utf-8").read()
    i = src.index(start_marker)
    j = src.index(end_marker, i)
    out = src[:i] + new_text + src[j:]
    open(path, "w", encoding="utf-8", newline="\n").write(out)


def main():
    # 1) LangDef.cpp
    rows = []
    for ts, name, exts, files, lc, bs, be, ai, grp in LANGS:
        fields = [
            'L"%s"' % (ts or "text"),
            'L"%s"' % name,
            'L"%s"' % exts,
            ('L"%s"' % files) if files else "NULL",
            cstr(ts),
            cstr(lc),
            cstr(bs),
            cstr(be),
            "true" if ai else "false",
        ]
        rows.append("    {" + ", ".join(fields) + "},")
    replace_block("src/LangDef.cpp", "const SLangDef g_langs[] = {", "};",
                  "const SLangDef g_langs[] = {\n" + "\n".join(rows) + "\n")
    print("LangDef.cpp          %d 条" % len(LANGS))

    # 2) menu_language.xml —— 一级菜单按显示名首字母 A~Z，二级是该字母下的语言。
    # 菜单 id = 5000 + 语言表下标，与显示顺序无关（MainWnd_Cmd.cpp 只用 id 减基数），
    # 所以这里可以任意重排菜单项，不必动 LangDef.cpp / ids.h / 命令分发。
    # LANGS 最后一列的「分组号」是旧版按类别分组留下的，现在不再参与菜单生成。
    def index_letter(name):
        for ch in name:
            if ch.isascii() and ch.isalpha():
                return ch.upper()
        return "#"

    buckets = {}
    for i, item in enumerate(LANGS):
        if i == 0:
            continue  # 纯文本单独放顶层
        buckets.setdefault(index_letter(item[1]), []).append((i, item[1]))

    # 单个子菜单超过 12 项会顶出屏幕（SOUI 菜单不会自动分列），
    # 所以大字母桶再切一层「分块」子菜单：一级字母 → 分块 → 语言（三级）。
    # 小块仍是原来的两级。分块标签用序号区间，配合字母即可定位。
    CHUNK = 12
    lines = ['  <menuItem id="5000" text="%s" />' % LANGS[0][1], '  <sep />']
    chunked = 0
    for letter in sorted(buckets):
        entries = sorted(buckets[letter], key=lambda t: t[1].lower())
        lines.append('  <menuItem text="%s">' % letter)
        if len(entries) <= CHUNK:
            for i, name in entries:
                lines.append('    <menuItem id="%d" text="%s" />' % (5000 + i, name))
        else:
            chunked += 1
            # 均匀分成 ceil(n/CHUNK) 块，避免出现只有 1~2 项的碎块
            import math
            parts = math.ceil(len(entries) / CHUNK)
            size = math.ceil(len(entries) / parts)
            for start in range(0, len(entries), size):
                part = entries[start:start + size]
                label = "%s %d-%d" % (letter, start + 1, start + len(part))
                lines.append('    <menuItem text="%s">' % label)
                for i, name in part:
                    lines.append('      <menuItem id="%d" text="%s" />' % (5000 + i, name))
                lines.append('    </menuItem>')
        lines.append('  </menuItem>')

    xml = ('<?xml version="1.0" encoding="utf-8"?>\n'
           '<!-- 由 tools/sync_languages.py 生成；菜单 id = 5000 + 语言表下标 -->\n'
           '<!-- 一级 A~Z 字母索引；超过 12 项的字母再分一块，避免子菜单超出屏幕 -->\n'
           # 26 个字母组按 26px 行高会顶到窗口底部、Z 看不见；压到 20px 全部可见
           '<menuRoot itemHeight="20" itemPadding="0,0,16,0" textMargin="8" maxWidth="340">\n'
           + "\n".join(lines) + "\n</menuRoot>\n")
    open("uires/smenu/menu_language.xml", "w", encoding="utf-8", newline="\n").write(xml)
    print("menu_language.xml    %d 项（A~Z 共 %d 组，其中 %d 组做分块）"
          % (len(LANGS), len(buckets), chunked))

    # 3) ids.h
    p = "src/ids.h"
    s = open(p, encoding="utf-8").read()
    s = re.sub(r"#define LANG_MENU_COUNT \d+",
               "#define LANG_MENU_COUNT %d" % len(LANGS), s)
    open(p, "w", encoding="utf-8", newline="\n").write(s)
    print("ids.h                LANG_MENU_COUNT = %d" % len(LANGS))

    # 4) TsLanguages.cpp
    rows = []
    for ts, *_rest in LANGS:
        if not ts:
            continue
        rows.append('    {"%s", L"ts-%s.dll", "tree_sitter_%s"},'
                    % (ts, ts, ts.replace("-", "_")))
    replace_block("src/ts/TsLanguages.cpp", "const STsLangEntry g_tsLangs[] = {", "};",
                  "const STsLangEntry g_tsLangs[] = {\n" + "\n".join(rows) + "\n")
    print("TsLanguages.cpp      %d 条" % len(rows))

    # 5) CMakeLists.txt
    names = [ts for ts, *_rest in LANGS if ts]
    replace_block("CMakeLists.txt", "set(TS_GRAMMARS\n", ")",
                  "set(TS_GRAMMARS\n    " + "\n    ".join(names) + "\n")
    print("CMakeLists.txt       %d 个语法" % len(names))

    # 6) gen_ts_queries.py
    p = "tools/gen_ts_queries.py"
    s = open(p, encoding="utf-8").read()
    i = s.index("LANGS = [")
    j = s.index("]", i)
    s = s[:i] + "LANGS = [\n" + "".join('    "%s",\n' % n for n in names) + s[j:]
    open(p, "w", encoding="utf-8", newline="\n").write(s)
    print("gen_ts_queries.py    %d 个" % len(names))


if __name__ == "__main__":
    main()
