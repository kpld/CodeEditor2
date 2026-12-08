#include "stdafx.h"
#include "LangDef.h"

#include <wchar.h>

// ===========================================================================
// 语言表
//
// 高亮由 tree-sitter 完成：pszGrammar 是语法名，必须与
// src/ts/TsQueries.h / TsHighlighter.cpp 中注册的语法一致。
// 菜单 uires/smenu/menu_language.xml 的 id = CMD_LANG_BASE(1400) + 本表下标，
// 顺序必须与本表严格一致。
// ===========================================================================
namespace
{
const SLangDef g_langs[] = {
    {L"text", L"纯文本", L"", NULL, NULL, NULL, NULL, NULL, false},
    {L"c", L"C", L".c", NULL, "c", "//", "/*", "*/", true},
    {L"cpp", L"C++", L".cpp;.hpp;.cc;.cxx;.h;.hh;.hxx;.ipp", NULL, "cpp", "//", "/*", "*/", true},
    {L"c-sharp", L"C#", L".cs", NULL, "c-sharp", "//", "/*", "*/", true},
    {L"objc", L"Objective-C", L".m;.mm", NULL, "objc", "//", "/*", "*/", true},
    {L"java", L"Java", L".java", NULL, "java", "//", "/*", "*/", true},
    {L"kotlin", L"Kotlin", L".kt;.kts", NULL, "kotlin", "//", "/*", "*/", true},
    {L"scala", L"Scala", L".scala;.sc", NULL, "scala", "//", "/*", "*/", true},
    {L"swift", L"Swift", L".swift", NULL, "swift", "//", "/*", "*/", true},
    {L"go", L"Go", L".go", NULL, "go", "//", "/*", "*/", true},
    {L"rust", L"Rust", L".rs", NULL, "rust", "//", "/*", "*/", true},
    {L"zig", L"Zig", L".zig", NULL, "zig", "//", NULL, NULL, true},
    {L"fsharp", L"F#", L".fs;.fsi;.fsx;.fsscript", NULL, "fsharp", "//", "(*", "*)", true},
    {L"javascript", L"JavaScript", L".js;.jsx;.mjs;.cjs", NULL, "javascript", "//", "/*", "*/", true},
    {L"typescript", L"TypeScript", L".ts;.tsx;.mts;.cts", NULL, "typescript", "//", "/*", "*/", true},
    {L"python", L"Python", L".py;.pyw;.pyi", NULL, "python", "#", NULL, NULL, true},
    {L"ruby", L"Ruby", L".rb;.rake", L"gemfile;rakefile", "ruby", "#", "=begin", "=end", true},
    {L"php", L"PHP", L".php;.phtml", NULL, "php", "//", "/*", "*/", true},
    {L"lua", L"Lua", L".lua", NULL, "lua", "--", "--[[", "]]", true},
    {L"powershell", L"PowerShell", L".ps1;.psm1;.psd1", NULL, "powershell", "#", "<#", "#>", true},
    {L"bash", L"Shell (Bash)", L".sh;.bash", NULL, "bash", "#", NULL, NULL, true},
    {L"perl", L"Perl", L".pl;.pm;.t;.pod", NULL, "perl", "#", NULL, NULL, true},
    {L"r", L"R", L".r;.rmd;.rdata", L".rprofile", "r", "#", NULL, NULL, true},
    {L"dart", L"Dart", L".dart", NULL, "dart", "//", "/*", "*/", true},
    {L"groovy", L"Groovy", L".groovy;.gvy;.gradle", L"build.gradle;settings.gradle", "groovy", "//", "/*", "*/", true},
    {L"haskell", L"Haskell", L".hs;.lhs", NULL, "haskell", "--", "{-", "-}", true},
    {L"ocaml", L"OCaml", L".ml;.mli", NULL, "ocaml", NULL, "(*", "*)", true},
    {L"julia", L"Julia", L".jl", NULL, "julia", "#", "#=", "=#", true},
    {L"clojure", L"Clojure", L".clj;.cljs;.cljc;.edn", L"deps.edn;project.clj", "clojure", ";", NULL, NULL, true},
    {L"elixir", L"Elixir", L".ex;.exs;.heex", L"mix.exs", "elixir", "#", NULL, NULL, true},
    {L"erlang", L"Erlang", L".erl;.hrl;.escript", NULL, "erlang", "%", NULL, NULL, true},
    {L"elm", L"Elm", L".elm", NULL, "elm", "--", "{-", "-}", true},
    {L"gleam", L"Gleam", L".gleam", L"gleam.toml", "gleam", "//", NULL, NULL, true},
    {L"rescript", L"ReScript", L".res;.resi", NULL, "rescript", "//", "/*", "*/", true},
    {L"commonlisp", L"Common Lisp", L".lisp;.lsp;.cl;.asd", NULL, "commonlisp", ";", "#|", "|#", true},
    {L"racket", L"Racket", L".rkt;.rktl;.rktd;.scrbl", NULL, "racket", ";", "#|", "|#", true},
    {L"nix", L"Nix", L".nix", L"flake.nix;default.nix;shell.nix", "nix", "#", "/*", "*/", true},
    {L"nim", L"Nim", L".nim;.nims;.nimble", NULL, "nim", "#", "#[", "]#", true},
    {L"d", L"D", L".d;.di", NULL, "d", "//", "/*", "*/", true},
    {L"ada", L"Ada", L".adb;.ads;.ada", NULL, "ada", "--", NULL, NULL, true},
    {L"fortran", L"Fortran", L".f;.for;.f90;.f95;.f03;.f08", NULL, "fortran", "!", NULL, NULL, true},
    {L"matlab", L"MATLAB", L".matlab", NULL, "matlab", "%", "%{", "%}", true},
    {L"solidity", L"Solidity", L".sol", NULL, "solidity", "//", "/*", "*/", true},
    {L"gdscript", L"GDScript", L".gd", L"project.godot", "gdscript", "#", NULL, NULL, true},
    {L"vim", L"Vim Script", L".vim;.vimrc", NULL, "vim", "\"", NULL, NULL, false},
    {L"pascal", L"Pascal", L".pas;.pp;.dpr;.lpr", NULL, "pascal", "//", "{", "}", true},
    {L"crystal", L"Crystal", L".cr", L"shard.yml", "crystal", "#", NULL, NULL, true},
    {L"v", L"V", L".vlang;.vv", NULL, "v", "//", "/*", "*/", true},
    {L"odin", L"Odin", L".odin", NULL, "odin", "//", "/*", "*/", true},
    {L"html", L"HTML", L".html;.htm;.xhtml", NULL, "html", NULL, "<!--", "-->", true},
    {L"css", L"CSS", L".css", NULL, "css", NULL, "/*", "*/", true},
    {L"scss", L"SCSS", L".scss;.sass", NULL, "scss", "//", "/*", "*/", true},
    {L"less", L"Less", L".less", NULL, "less", "//", "/*", "*/", true},
    {L"vue", L"Vue", L".vue", NULL, "vue", NULL, "<!--", "-->", true},
    {L"svelte", L"Svelte", L".svelte", NULL, "svelte", NULL, "<!--", "-->", true},
    {L"xml", L"XML", L".xml;.xaml;.svg;.plist;.xsl", NULL, "xml", NULL, "<!--", "-->", true},
    {L"astro", L"Astro", L".astro", NULL, "astro", NULL, "<!--", "-->", true},
    {L"jsdoc", L"JSDoc", L".jsdoc", NULL, "jsdoc", NULL, NULL, NULL, false},
    {L"graphql", L"GraphQL", L".graphql;.gql;.graphqls", NULL, "graphql", "#", NULL, NULL, true},
    {L"markdown", L"Markdown", L".md;.markdown;.mdown", NULL, "markdown", NULL, "<!--", "-->", false},
    {L"qmljs", L"QML / JS", L".qml;.qmltypes", NULL, "qmljs", "//", "/*", "*/", true},
    {L"jinja", L"Jinja", L".jinja;.jinja2;.j2", NULL, "jinja", NULL, "{#", "#}", true},
    {L"pug", L"Pug", L".pug;.jade", NULL, "pug", "//", NULL, NULL, true},
    {L"twig", L"Twig", L".twig", NULL, "twig", NULL, "{#", "#}", true},
    {L"liquid", L"Liquid", L".liquid", NULL, "liquid", NULL, "{%", "%}", false},
    {L"latex", L"LaTeX", L".tex;.sty;.cls;.dtx", NULL, "latex", "%", NULL, NULL, false},
    {L"typst", L"Typst", L".typ", NULL, "typst", "//", "/*", "*/", true},
    {L"rst", L"reStructuredText", L".rst;.rest", NULL, "rst", "..", NULL, NULL, false},
    {L"mermaid", L"Mermaid", L".mmd;.mermaid", NULL, "mermaid", "%%", NULL, NULL, false},
    {L"org", L"Org", L".org", NULL, "org", "#", NULL, NULL, false},
    {L"djot", L"Djot", L".djot;.dj", NULL, "djot", NULL, "{%", "%}", false},
    {L"dot", L"DOT / Graphviz", L".dot;.gv", NULL, "dot", "//", "/*", "*/", true},
    {L"bibtex", L"BibTeX", L".bib", NULL, "bibtex", "%", NULL, NULL, false},
    {L"json", L"JSON", L".json;.jsonc", NULL, "json", NULL, NULL, NULL, true},
    {L"yaml", L"YAML", L".yml;.yaml", NULL, "yaml", "#", NULL, NULL, true},
    {L"toml", L"TOML", L".toml", NULL, "toml", "#", NULL, NULL, true},
    {L"sql", L"SQL", L".sql;.ddl;.dml", NULL, "sql", "--", "/*", "*/", true},
    {L"properties", L"INI / 配置", L".ini;.cfg;.conf;.properties", NULL, "properties", ";", NULL, NULL, false},
    {L"csv", L"CSV", L".csv;.tsv", NULL, "csv", NULL, NULL, NULL, false},
    {L"diff", L"Diff / Patch", L".diff;.patch", NULL, "diff", NULL, NULL, NULL, false},
    {L"hcl", L"HCL / Terraform", L".hcl;.tf;.tfvars", NULL, "hcl", "#", "/*", "*/", true},
    {L"json5", L"JSON5", L".json5", NULL, "json5", "//", "/*", "*/", true},
    {L"nginx", L"Nginx", L".nginx", L"nginx.conf", "nginx", "#", NULL, NULL, false},
    {L"rego", L"Rego", L".rego", NULL, "rego", "#", NULL, NULL, true},
    {L"starlark", L"Starlark", L".star;.bzl", L"build.bazel;workspace.bazel;module.bazel", "starlark", "#", NULL, NULL, true},
    {L"kdl", L"KDL", L".kdl", NULL, "kdl", "//", NULL, NULL, true},
    {L"cue", L"CUE", L".cue", NULL, "cue", "//", "/*", "*/", true},
    {L"dhall", L"Dhall", L".dhall", NULL, "dhall", "--", "{-", "-}", true},
    {L"jsonnet", L"Jsonnet", L".jsonnet;.libsonnet", NULL, "jsonnet", "//", "/*", "*/", true},
    {L"editorconfig", L"EditorConfig", L"", L".editorconfig", "editorconfig", "#", NULL, NULL, false},
    {L"gitcommit", L"Git Commit", L".gitcommit", L"commit_editmsg;merge_msg;tag_editmsg", "gitcommit", "#", NULL, NULL, false},
    {L"gitignore", L"Git Ignore", L"", L".gitignore;.dockerignore;.npmignore;.eslintignore", "gitignore", "#", NULL, NULL, false},
    {L"http", L"HTTP", L".http", NULL, "http", "#", NULL, NULL, false},
    {L"hurl", L"Hurl", L".hurl", NULL, "hurl", "#", NULL, NULL, false},
    {L"regex", L"Regex", L".regex", NULL, "regex", NULL, NULL, NULL, false},
    {L"hjson", L"HJSON", L".hjson", NULL, "hjson", "#", "/*", "*/", true},
    {L"nickel", L"Nickel", L".ncl", NULL, "nickel", "#", NULL, NULL, true},
    {L"make", L"Makefile", L".mk", L"makefile;gnumakefile", "make", "#", NULL, NULL, true},
    {L"just", L"Just", L".just", L"justfile;.justfile", "just", "#", NULL, NULL, true},
    {L"cmake", L"CMake", L".cmake", L"cmakelists.txt", "cmake", "#", "#[[", "]]", true},
    {L"meson", L"Meson", L"", L"meson.build;meson_options.txt", "meson", "#", NULL, NULL, true},
    {L"dockerfile", L"Dockerfile", L".dockerfile", L"dockerfile", "dockerfile", "#", NULL, NULL, true},
    {L"proto", L"Protocol Buffers", L".proto", NULL, "proto", "//", "/*", "*/", true},
    {L"glsl", L"GLSL", L".glsl;.vert;.frag;.vs;.geom;.comp", NULL, "glsl", "//", "/*", "*/", true},
    {L"wgsl", L"WGSL", L".wgsl;.wgpu", NULL, "wgsl", "//", "/*", "*/", true},
    {L"hlsl", L"HLSL", L".hlsl;.hlsli;.fx;.fxh", NULL, "hlsl", "//", "/*", "*/", true},
    {L"verilog", L"Verilog", L".v;.vh;.vp", NULL, "verilog", "//", "/*", "*/", true},
    {L"systemverilog", L"SystemVerilog", L".sv;.svh;.vlog", NULL, "systemverilog", "//", "/*", "*/", true},
    {L"vhdl", L"VHDL", L".vhd;.vhdl;.vho", NULL, "vhdl", "--", NULL, NULL, true},
    {L"query", L"TSQuery", L".scm", NULL, "query", ";", NULL, NULL, false},
    {L"tcl", L"Tcl", L".tcl;.tk", NULL, "tcl", "#", NULL, NULL, true},
    {L"awk", L"AWK", L".awk;.gawk", NULL, "awk", "#", NULL, NULL, true},
    {L"fish", L"Fish", L".fish", NULL, "fish", "#", NULL, NULL, true},
    {L"cuda", L"CUDA", L".cu;.cuh", NULL, "cuda", "//", "/*", "*/", true},
    {L"llvm", L"LLVM IR", L".ll", NULL, "llvm", ";", NULL, NULL, false},
    {L"asm", L"Assembly", L".asm;.s", NULL, "asm", ";", NULL, NULL, false},
    {L"promql", L"PromQL", L".promql;.prom", NULL, "promql", "#", NULL, NULL, false},
    {L"mlir", L"MLIR", L".mlir", NULL, "mlir", "//", NULL, NULL, false},
    {L"nasm", L"NASM", L".nasm;.nas", NULL, "nasm", ";", NULL, NULL, false},
    {L"smali", L"Smali", L".smali", NULL, "smali", "#", NULL, NULL, true},
    {L"blade", L"Blade", L".blade", NULL, "blade", NULL, "{{--", "--}}", true},
    {L"embedded_template", L"ERB / EJS", L".erb;.ejs", NULL, "embedded_template", NULL, "<%#", "%>", false},
    {L"razor", L"Razor", L".razor;.cshtml", NULL, "razor", NULL, "@*", "*@", true},
    {L"slim", L"Slim", L".slim", NULL, "slim", "/", NULL, NULL, true},
    {L"jq", L"jq", L".jq", NULL, "jq", "#", NULL, NULL, false},
    {L"sparql", L"SPARQL", L".rq;.sparql", NULL, "sparql", "#", NULL, NULL, false},
    {L"prql", L"PRQL", L".prql", NULL, "prql", "#", NULL, NULL, false},
    {L"bicep", L"Bicep", L".bicep", NULL, "bicep", "//", "/*", "*/", true},
    {L"capnp", L"Cap'n Proto", L".capnp", NULL, "capnp", "#", NULL, NULL, true},
    {L"thrift", L"Thrift", L".thrift", NULL, "thrift", "//", "/*", "*/", true},
    {L"prisma", L"Prisma", L".prisma", NULL, "prisma", "//", "/*", "*/", true},
    {L"pkl", L"Pkl", L".pkl;.pcl", NULL, "pkl", "//", "/*", "*/", true},
    {L"vala", L"Vala", L".vala;.vapi", NULL, "vala", "//", "/*", "*/", true},
    {L"ninja", L"Ninja", L".ninja", L"build.ninja", "ninja", "#", NULL, NULL, true},
    {L"git_config", L"Git Config", L"", L".gitconfig;gitconfig", "git_config", "#", NULL, NULL, false},
    {L"gitattributes", L"Git Attributes", L"", L".gitattributes", "gitattributes", "#", NULL, NULL, false},
    {L"git_rebase", L"Git Rebase", L"", L"git-rebase-todo", "git_rebase", "#", NULL, NULL, false},
    {L"purescript", L"PureScript", L".purs", NULL, "purescript", "--", "{-", "-}", true},
    {L"idris", L"Idris", L".idr;.lidr", NULL, "idris", "--", "{-", "-}", true},
    {L"c3", L"C3", L".c3;.c3i", NULL, "c3", "//", "/*", "*/", true},
    {L"smithy", L"Smithy", L".smithy", NULL, "smithy", "//", NULL, NULL, true},
    {L"typespec", L"TypeSpec", L".tsp", NULL, "typespec", "//", "/*", "*/", true},
    {L"hocon", L"HOCON", L".hocon", NULL, "hocon", "#", "/*", "*/", true},
    {L"textproto", L"TextProto", L".textproto;.textpb", NULL, "textproto", "#", NULL, NULL, true},
    {L"ron", L"RON", L".ron", NULL, "ron", "//", "/*", "*/", true},
    {L"ledger", L"Ledger", L".ledger;.ldg", NULL, "ledger", ";", NULL, NULL, false},
    {L"beancount", L"Beancount", L".beancount;.bean", NULL, "beancount", ";", NULL, NULL, false},
    {L"elvish", L"Elvish", L".elv", NULL, "elvish", "#", NULL, NULL, true},
    {L"slint", L"Slint", L".slint", NULL, "slint", "//", "/*", "*/", true},
    {L"groq", L"GROQ", L".groq", NULL, "groq", "//", NULL, NULL, false},
    {L"vrl", L"VRL", L".vrl", NULL, "vrl", "#", NULL, NULL, false},
    {L"ql", L"QL", L".ql;.qll", NULL, "ql", "//", "/*", "*/", true},
    {L"gdshader", L"GDShader", L".gdshader", NULL, "gdshader", "//", "/*", "*/", true},
    {L"ispc", L"ISPC", L".ispc;.isph", NULL, "ispc", "//", "/*", "*/", true},
    {L"caddy", L"Caddyfile", L".caddy", L"caddyfile", "caddy", "#", NULL, NULL, false},
    {L"gn", L"GN", L".gn;.gni", L"build.gn", "gn", "#", NULL, NULL, true},
    {L"vento", L"Vento", L".vto", NULL, "vento", NULL, "{{#", "#}}", false},
    {L"hack", L"Hack", L".hack", NULL, "hack", "//", "/*", "*/", true},
    {L"hare", L"Hare", L".ha", NULL, "hare", "//", "/*", "*/", true},
    {L"inko", L"Inko", L".inko", NULL, "inko", "#", NULL, NULL, true},
    {L"pony", L"Pony", L".pony", NULL, "pony", "//", "/*", "*/", true},
    {L"roc", L"Roc", L".roc", NULL, "roc", "#", NULL, NULL, true},
    {L"wing", L"Wing", L".w", NULL, "wing", "//", "/*", "*/", true},
    {L"fennel", L"Fennel", L".fnl", NULL, "fennel", ";", NULL, NULL, true},
    {L"eex", L"EEx", L".eex", NULL, "eex", NULL, "<%#", "%>", false},
    {L"glimmer", L"Glimmer", L".hbs;.handlebars;.gjs;.gts", NULL, "glimmer", NULL, "{{!--", "--}}", false},
    {L"htmldjango", L"Django HTML", L".django;.djhtml", NULL, "htmldjango", NULL, "<!--", "-->", false},
    {L"gotmpl", L"Go Template", L".gotmpl;.tmpl", NULL, "gotmpl", NULL, "{{/*", "*/}}", false},
    {L"vimdoc", L"Vimdoc", L".vimdoc;.vimhelp", NULL, "vimdoc", NULL, NULL, NULL, false},
    {L"rnoweb", L"Rnoweb", L".rnw;.rnoweb", NULL, "rnoweb", NULL, NULL, NULL, false},
    {L"gomod", L"Go Mod", L"", L"go.mod", "gomod", "//", NULL, NULL, false},
    {L"gowork", L"Go Work", L"", L"go.work", "gowork", "//", NULL, NULL, false},
    {L"gosum", L"Go Sum", L"", L"go.sum", "gosum", NULL, NULL, NULL, false},
    {L"puppet", L"Puppet", L".puppet", NULL, "puppet", "#", NULL, NULL, true},
    {L"zsh", L"Zsh", L".zsh", NULL, "zsh", "#", NULL, NULL, true},
    {L"kconfig", L"Kconfig", L".kconfig", L"kconfig", "kconfig", "#", NULL, NULL, false},
    {L"circom", L"Circom", L".circom", NULL, "circom", "//", "/*", "*/", true},
    {L"arduino", L"Arduino", L".ino", NULL, "arduino", "//", "/*", "*/", true},
    {L"bitbake", L"BitBake", L".bb;.bbappend;.bbclass", NULL, "bitbake", "#", NULL, NULL, true},
    {L"devicetree", L"DeviceTree", L".dts;.dtsi;.dtso", NULL, "devicetree", "//", "/*", "*/", true},
    {L"fidl", L"FIDL", L".fidl", NULL, "fidl", "//", "/*", "*/", true},
    {L"idl", L"IDL", L".idl;.webidl", NULL, "idl", "//", "/*", "*/", true},
    {L"janet_simple", L"Janet", L".janet", NULL, "janet_simple", "#", NULL, NULL, true},
    {L"kcl", L"KCL", L".kcl", NULL, "kcl", "#", NULL, NULL, true},
    {L"linkerscript", L"Linker Script", L".ld;.lds", NULL, "linkerscript", NULL, "/*", "*/", false},
    {L"rbs", L"RBS", L".rbs", NULL, "rbs", "#", NULL, NULL, true},
    {L"slang", L"Slang", L".slang", NULL, "slang", "//", "/*", "*/", true},
    {L"sourcepawn", L"SourcePawn", L".sp", NULL, "sourcepawn", "//", "/*", "*/", true},
    {L"squirrel", L"Squirrel", L".nut", NULL, "squirrel", "//", "/*", "*/", true},
    {L"sproto", L"Sproto", L".sproto", NULL, "sproto", "#", NULL, NULL, true},
    {L"ssh_config", L"SSH Config", L".sshconfig", L"ssh_config", "ssh_config", "#", NULL, NULL, false},
    {L"systemtap", L"SystemTap", L".stp", NULL, "systemtap", "//", "/*", "*/", true},
    {L"tiger", L"Tiger", L".tig", NULL, "tiger", NULL, "/*", "*/", true},
    {L"vhs", L"VHS", L".tape", NULL, "vhs", "#", NULL, NULL, false},
    {L"xresources", L"Xresources", L".xresources", L".xresources", "xresources", "!", NULL, NULL, false},
    {L"robots_txt", L"Robots.txt", L"", L"robots.txt", "robots_txt", "#", NULL, NULL, false},
    {L"desktop", L"Desktop Entry", L".desktop", NULL, "desktop", "#", NULL, NULL, false},
    {L"authzed", L"Authzed", L".authzed;.zed", NULL, "authzed", "//", NULL, NULL, true},
    {L"bass", L"Bass", L".bass", NULL, "bass", ";", NULL, NULL, false},
    {L"brightscript", L"BrightScript", L".brs", NULL, "brightscript", "'", NULL, NULL, true},
    {L"cairo", L"Cairo", L".cairo", NULL, "cairo", "//", "/*", "*/", true},
    {L"bpftrace", L"bpftrace", L".bt", NULL, "bpftrace", "//", "/*", "*/", true},
    {L"cooklang", L"Cooklang", L".cook", NULL, "cooklang", "--", NULL, NULL, false},
    {L"corn", L"Corn", L".corn", NULL, "corn", "#", NULL, NULL, true},
    {L"faust", L"Faust", L".dsp", NULL, "faust", "//", "/*", "*/", true},
    {L"firrtl", L"FIRRTL", L".fir", NULL, "firrtl", ";", NULL, NULL, true},
    {L"gap", L"GAP", L".g;.gi", NULL, "gap", "#", NULL, NULL, true},
    {L"gnuplot", L"Gnuplot", L".gp;.gnu;.plt", NULL, "gnuplot", "#", NULL, NULL, true},
    {L"goctl", L"goctl", L".api", NULL, "goctl", "//", "/*", "*/", true},
    {L"godot_resource", L"Godot Resource", L".tres;.tscn", NULL, "godot_resource", ";", NULL, NULL, true},
    {L"gren", L"Gren", L".gren", NULL, "gren", "--", "{-", "-}", true},
    {L"hyprlang", L"Hyprlang", L".hypr", NULL, "hyprlang", "#", NULL, NULL, false},
    {L"kos", L"Kos", L".kos", NULL, "kos", "//", "/*", "*/", true},
    {L"liquidsoap", L"Liquidsoap", L".liq", NULL, "liquidsoap", "#", NULL, NULL, true},
    {L"nqc", L"NQC", L".nqc", NULL, "nqc", "//", "/*", "*/", true},
    {L"rasi", L"Rasi", L".rasi", NULL, "rasi", "#", NULL, NULL, true},
    {L"requirements", L"Requirements", L"", L"requirements.txt", "requirements", "#", NULL, NULL, false},
    {L"robot", L"Robot Framework", L".robot;.resource", NULL, "robot", "#", NULL, NULL, true},
    {L"typoscript", L"TypoScript", L".typoscript", NULL, "typoscript", "#", "/*", "*/", true},
    {L"wgsl_bevy", L"WGSL Bevy", L".wgslb", NULL, "wgsl_bevy", "//", "/*", "*/", true},
    {L"qmldir", L"qmldir", L"", L"qmldir", "qmldir", "#", NULL, NULL, false},
    {L"agda", L"Agda", L".agda;.lagda", NULL, "agda", "--", NULL, NULL, true},
    {L"angular", L"Angular", L".ng;.angular", NULL, "angular", NULL, "<!--", "-->", true},
    {L"apex", L"Apex", L".apex;.trigger2", NULL, "apex", "//", "/*", "*/", true},
    {L"bp", L"Blueprint", L".bp", NULL, "bp", "//", "/*", "*/", true},
    {L"chatito", L"Chatito", L".chatito", NULL, "chatito", "#", NULL, NULL, true},
    {L"comment", L"Comment", L".comment", NULL, "comment", "#", NULL, NULL, true},
    {L"cpon", L"CPON", L".cpon", NULL, "cpon", "//", "/*", "*/", true},
    {L"disassembly", L"Disassembly", L".disasm", NULL, "disassembly", "--", NULL, NULL, true},
    {L"doxygen", L"Doxygen", L".dox", NULL, "doxygen", "//", "/*", "*/", true},
    {L"dtd", L"DTD", L".dtd", NULL, "dtd", NULL, "<!--", "-->", true},
    {L"earthfile", L"Earthfile", L".earth", L"Earthfile", "earthfile", "//", "/*", "*/", true},
    {L"ebnf", L"EBNF", L".ebnf", NULL, "ebnf", "--", NULL, NULL, true},
    {L"eds", L"EDS", L".eds", NULL, "eds", "#", NULL, NULL, true},
    {L"elsa", L"Elsa", L".elsa", NULL, "elsa", "//", "/*", "*/", true},
    {L"enforce", L"Enforce", L".enforce", NULL, "enforce", "//", "/*", "*/", true},
    {L"facility", L"Facility", L".facility", NULL, "facility", "//", "/*", "*/", true},
    {L"foam", L"FOAM", L".foam", NULL, "foam", "//", "/*", "*/", true},
    {L"forth", L"Forth", L".fth;.forth", NULL, "forth", "--", NULL, NULL, true},
    {L"fsh", L"FSH", L".fsh", NULL, "fsh", "--", NULL, NULL, true},
    {L"func", L"Func", L".func", NULL, "func", "--", NULL, NULL, true},
    {L"gaptst", L"GAP Test", L".gaptst", NULL, "gaptst", "#", NULL, NULL, true},
    {L"glimmer_javascript", L"Glimmer JS", L".gjs2", NULL, "glimmer_javascript", "//", "/*", "*/", true},
    {L"glimmer_typescript", L"Glimmer TS", L".gts2", NULL, "glimmer_typescript", "//", "/*", "*/", true},
    {L"gpg", L"GPG Config", L".gpgconf", L"gpg.conf", "gpg", "#", NULL, NULL, true},
    {L"gstlaunch", L"GStreamer Launch", L".gstlaunch", NULL, "gstlaunch", "--", NULL, NULL, true},
    {L"haskell_persistent", L"Haskell Persistent", L".hspersistent", NULL, "haskell_persistent", "--", NULL, NULL, true},
    {L"heex", L"HEEx", L".heexx", NULL, "heex", NULL, "<!--", "-->", true},
    {L"helm", L"Helm", L".helm", NULL, "helm", "//", "/*", "*/", true},
    {L"hoon", L"Hoon", L".hoon", NULL, "hoon", "//", "/*", "*/", true},
    {L"ini", L"INI", L".ini2", NULL, "ini", "//", "/*", "*/", true},
    {L"javadoc", L"Javadoc", L".javadoc", NULL, "javadoc", "//", "/*", "*/", true},
    {L"jinja_inline", L"Jinja Inline", L".jinjai", NULL, "jinja_inline", NULL, "<!--", "-->", true},
    {L"jjdescription", L"Jujutsu Description", L".jjdescription", NULL, "jjdescription", "//", "/*", "*/", true},
    {L"kitty", L"Kitty Config", L".kitty", L"kitty.conf", "kitty", "//", "/*", "*/", true},
    {L"koto", L"Koto", L".koto", NULL, "koto", "--", NULL, NULL, true},
    {L"kusto", L"Kusto", L".kusto;.kql", NULL, "kusto", "//", "/*", "*/", true},
    {L"lalrpop", L"LALRPOP", L".lalrpop", NULL, "lalrpop", "--", NULL, NULL, true},
    {L"leo", L"Leo", L".leo", NULL, "leo", "//", "/*", "*/", true},
    {L"luadoc", L"LuaDoc", L".luadoc", NULL, "luadoc", "//", "/*", "*/", true},
    {L"luap", L"LuaP", L".luap", NULL, "luap", "//", "/*", "*/", true},
    {L"luau", L"Luau", L".luau", NULL, "luau", "//", "/*", "*/", true},
    {L"m68k", L"M68k", L".m68k", NULL, "m68k", "--", NULL, NULL, true},
    {L"markdown_inline", L"Markdown Inline", L".mdinline", NULL, "markdown_inline", "//", "/*", "*/", true},
    {L"menhir", L"Menhir", L".mly;.menhir", NULL, "menhir", "--", NULL, NULL, true},
    {L"nim_format_string", L"Nim Format String", L".nfs", NULL, "nim_format_string", "//", "/*", "*/", true},
    {L"nu", L"Nu", L".nu", NULL, "nu", "//", "/*", "*/", true},
    {L"objdump", L"Objdump", L".objdump", NULL, "objdump", "//", "/*", "*/", true},
    {L"ocaml_interface", L"OCaml Interface", L".ocamli", NULL, "ocaml_interface", "//", "/*", "*/", true},
    {L"ocamllex", L"OCamllex", L".mll", NULL, "ocamllex", "//", "/*", "*/", true},
    {L"passwd", L"Passwd", L".passwd", L"passwd", "passwd", "#", NULL, NULL, true},
    {L"pem", L"PEM", L".pem", NULL, "pem", "//", "/*", "*/", true},
    {L"php_only", L"PHP Only", L".phpo", NULL, "php_only", NULL, "<!--", "-->", true},
    {L"phpdoc", L"PHPDoc", L".phpdoc", NULL, "phpdoc", "//", "/*", "*/", true},
    {L"pioasm", L"PIO Assembly", L".pio;.pioasm", NULL, "pioasm", "//", "/*", "*/", true},
    {L"po", L"PO", L".po", NULL, "po", "#", NULL, NULL, true},
    {L"poe_filter", L"PoE Filter", L".filter", NULL, "poe_filter", "#", NULL, NULL, true},
    {L"printf", L"Printf", L".printf", NULL, "printf", "#", NULL, NULL, true},
    {L"psv", L"PSV", L".psv", NULL, "psv", "//", "/*", "*/", true},
    {L"pymanifest", L"PyManifest", L".pymanifest", L"MANIFEST.in", "pymanifest", "//", "/*", "*/", true},
    {L"ralph", L"Ralph", L".ralph", NULL, "ralph", "//", "/*", "*/", true},
    {L"re2c", L"re2c", L".re2c", NULL, "re2c", "--", NULL, NULL, true},
    {L"readline", L"Readline", L".inputrc", L"inputrc", "readline", "//", "/*", "*/", true},
    {L"rifleconf", L"rifle.conf", L".rifleconf", L"rifle.conf", "rifleconf", "//", "/*", "*/", true},
    {L"runescript", L"RuneScript", L".runescript", NULL, "runescript", "--", NULL, NULL, true},
    {L"scfg", L"SCFG", L".scfg", NULL, "scfg", "--", NULL, NULL, true},
    {L"scheme", L"Scheme", L".scheme;.ss", NULL, "scheme", "--", NULL, NULL, true},
    {L"sflog", L"SF Log", L".sflog", NULL, "sflog", "//", "/*", "*/", true},
    {L"snakemake", L"Snakemake", L".smk", L"Snakefile", "snakemake", "//", "/*", "*/", true},
    {L"snl", L"SNL", L".snl", NULL, "snl", "--", NULL, NULL, true},
    {L"soql", L"SOQL", L".soql", NULL, "soql", "//", "/*", "*/", true},
    {L"sosl", L"SOSL", L".sosl", NULL, "sosl", "//", "/*", "*/", true},
    {L"strace", L"strace", L".strace", NULL, "strace", "//", "/*", "*/", true},
    {L"styled", L"Styled", L".styled", NULL, "styled", "#", NULL, NULL, true},
    {L"supercollider", L"SuperCollider", L".scd;.scly", NULL, "supercollider", "--", NULL, NULL, true},
    {L"superhtml", L"SuperHTML", L".superhtml", NULL, "superhtml", NULL, "<!--", "-->", true},
    {L"surface", L"Surface", L".surface", NULL, "surface", NULL, "<!--", "-->", true},
    {L"sway", L"Sway", L".sw", NULL, "sway", "--", NULL, NULL, true},
    {L"sxhkdrc", L"sxhkdrc", L".sxhkdrc", L"sxhkdrc", "sxhkdrc", "//", "/*", "*/", true},
    {L"t32", L"T32", L".t32", NULL, "t32", "--", NULL, NULL, true},
    {L"tablegen", L"TableGen", L".td", NULL, "tablegen", "--", NULL, NULL, true},
    {L"tact", L"Tact", L".tact", NULL, "tact", "--", NULL, NULL, true},
    {L"teal", L"Teal", L".tl", NULL, "teal", "--", NULL, NULL, true},
    {L"templ", L"Templ", L".templ", NULL, "templ", "//", "/*", "*/", true},
    {L"tera", L"Tera", L".tera", NULL, "tera", "//", "/*", "*/", true},
    {L"terraform", L"Terraform", L".terraform", NULL, "terraform", "//", "/*", "*/", true},
    {L"tlaplus", L"TLA+", L".tla", NULL, "tlaplus", "--", NULL, NULL, true},
    {L"todotxt", L"Todo.txt", L".todotxt", L"todo.txt", "todotxt", "#", NULL, NULL, true},
    {L"tsv", L"TSV", L".tab", NULL, "tsv", "#", NULL, NULL, true},
    {L"tsx", L"TSX", L".mtsx", NULL, "tsx", "//", "/*", "*/", true},
    {L"turtle", L"Turtle", L".ttl", NULL, "turtle", "//", "/*", "*/", true},
    {L"udev", L"udev", L".udev;.rules", NULL, "udev", "//", "/*", "*/", true},
    {L"ungrammar", L"Ungrammar", L".ungram", NULL, "ungrammar", "--", NULL, NULL, true},
    {L"unison", L"Unison", L".u", NULL, "unison", "--", NULL, NULL, true},
    {L"usd", L"USD", L".usd;.usda", NULL, "usd", "//", "/*", "*/", true},
    {L"uxntal", L"Uxntal", L".tal", NULL, "uxntal", "--", NULL, NULL, true},
    {L"wit", L"WIT", L".wit", NULL, "wit", "--", NULL, NULL, true},
    {L"wxml", L"WXML", L".wxml", NULL, "wxml", NULL, "<!--", "-->", true},
    {L"xcompose", L"XCompose", L".xcompose", L"XCompose", "xcompose", "//", "/*", "*/", true},
    {L"yang", L"YANG", L".yang", NULL, "yang", "//", "/*", "*/", true},
    {L"yuck", L"Yuck", L".yuck", NULL, "yuck", "--", NULL, NULL, true},
    {L"ziggy", L"Ziggy", L".ziggy", NULL, "ziggy", "--", NULL, NULL, true},
    {L"ziggy_schema", L"Ziggy Schema", L".ziggy-schema", NULL, "ziggy_schema", "--", NULL, NULL, true},
};

const int g_nLangCount = (int)(sizeof(g_langs) / sizeof(g_langs[0]));

// 小写化（就地）
void ToLower(wchar_t* psz)
{
    for (; *psz; ++psz)
    {
        if (*psz >= L'A' && *psz <= L'Z')
            *psz = (wchar_t)(*psz - L'A' + L'a');
    }
}
} // namespace

namespace Lang
{
int GetCount()
{
    return g_nLangCount;
}

const SLangDef* Get(int nIndex)
{
    if (nIndex < 0 || nIndex >= g_nLangCount)
        nIndex = 0;
    return &g_langs[nIndex];
}

int GetTextIndex()
{
    return 0;
}

int FindById(const wchar_t* pszId)
{
    if (!pszId)
        return GetTextIndex();
    for (int i = 0; i < g_nLangCount; i++)
    {
        if (_wcsicmp(g_langs[i].pszId, pszId) == 0)
            return i;
    }
    return GetTextIndex();
}

int FindByFileName(const wchar_t* pszFileName)
{
    if (!pszFileName || !*pszFileName)
        return GetTextIndex();

    // 取文件名部分（去掉目录）
    const wchar_t* pszName = pszFileName;
    for (const wchar_t* p = pszFileName; *p; ++p)
    {
        if (*p == L'\\' || *p == L'/')
            pszName = p + 1;
    }

    wchar_t szName[MAX_PATH] = {0};
    wcsncpy(szName, pszName, MAX_PATH - 1);
    ToLower(szName);

    // 1) 特殊文件名优先（如 Makefile）
    for (int i = 0; i < g_nLangCount; i++)
    {
        const wchar_t* pszList = g_langs[i].pszFileNames;
        if (!pszList)
            continue;
        const wchar_t* p = pszList;
        while (*p)
        {
            const wchar_t* pEnd = wcschr(p, L';');
            size_t         nLen = pEnd ? (size_t)(pEnd - p) : wcslen(p);
            // szName 已经 ToLower，而表里的文件名保留原始大小写（Earthfile / Snakefile），
            // 必须用不区分大小写的比较，否则这类特殊文件名永远匹配不上、降级为纯文本。
            if (nLen > 0 && wcslen(szName) == nLen && _wcsnicmp(szName, p, nLen) == 0)
                return i;
            if (!pEnd)
                break;
            p = pEnd + 1;
        }
    }

    // 2) 扩展名（取最后一个 '.'，扩展名匹配不区分大小写）
    const wchar_t* pszDot = wcsrchr(szName, L'.');
    if (!pszDot)
        return GetTextIndex();

    for (int i = 0; i < g_nLangCount; i++)
    {
        const wchar_t* pszList = g_langs[i].pszExts;
        if (!pszList || !*pszList)
            continue;
        const wchar_t* p = pszList;
        while (*p)
        {
            const wchar_t* pEnd = wcschr(p, L';');
            size_t         nLen = pEnd ? (size_t)(pEnd - p) : wcslen(p);
            if (nLen > 0 && _wcsnicmp(pszDot, p, nLen) == 0 && pszDot[nLen] == 0)
                return i;
            if (!pEnd)
                break;
            p = pEnd + 1;
        }
    }

    return GetTextIndex();
}
} // namespace Lang
