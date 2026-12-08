#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
把各 tree-sitter 语法的 queries/highlights.scm 打包成 C++ 头文件 src/ts/TsQueries.h。

为什么要内嵌而不是运行时读文件：
  - 资源目录（uires）已经被 CMake 复制到 exe 旁边，但 .scm 属于「代码数据」，
    内嵌后即使资源目录缺失也能高亮，少一类部署故障。

用法（在 CodeEditor2 目录下）：
  python tools/gen_ts_queries.py

新增语言时：
  1. 把语法源码放到 third_party/grammars/tree-sitter-<name>/
  2. 在下面的 LANGS 里加一项
  3. 重新运行本脚本，并在 CMakeLists.txt 的 TS_GRAMMARS 里加同名条目
"""

import os
import sys

# 顺序必须与 src/LangDef.cpp 的 g_langs 中带语法的条目一致（不含纯文本）
LANGS = [
    "c",
    "cpp",
    "c-sharp",
    "objc",
    "java",
    "kotlin",
    "scala",
    "swift",
    "go",
    "rust",
    "zig",
    "fsharp",
    "javascript",
    "typescript",
    "python",
    "ruby",
    "php",
    "lua",
    "powershell",
    "bash",
    "perl",
    "r",
    "dart",
    "groovy",
    "haskell",
    "ocaml",
    "julia",
    "clojure",
    "elixir",
    "erlang",
    "elm",
    "gleam",
    "rescript",
    "commonlisp",
    "racket",
    "nix",
    "nim",
    "d",
    "ada",
    "fortran",
    "matlab",
    "solidity",
    "gdscript",
    "vim",
    "pascal",
    "crystal",
    "v",
    "odin",
    "html",
    "css",
    "scss",
    "less",
    "vue",
    "svelte",
    "xml",
    "astro",
    "jsdoc",
    "graphql",
    "markdown",
    "qmljs",
    "jinja",
    "pug",
    "twig",
    "liquid",
    "latex",
    "typst",
    "rst",
    "mermaid",
    "org",
    "djot",
    "dot",
    "bibtex",
    "json",
    "yaml",
    "toml",
    "sql",
    "properties",
    "csv",
    "diff",
    "hcl",
    "json5",
    "nginx",
    "rego",
    "starlark",
    "kdl",
    "cue",
    "dhall",
    "jsonnet",
    "editorconfig",
    "gitcommit",
    "gitignore",
    "http",
    "hurl",
    "regex",
    "hjson",
    "nickel",
    "make",
    "just",
    "cmake",
    "meson",
    "dockerfile",
    "proto",
    "glsl",
    "wgsl",
    "hlsl",
    "verilog",
    "systemverilog",
    "vhdl",
    "query",
    "tcl",
    "awk",
    "fish",
    "cuda",
    "llvm",
    "asm",
    "promql",
    "mlir",
    "nasm",
    "smali",
    "blade",
    "embedded_template",
    "razor",
    "slim",
    "jq",
    "sparql",
    "prql",
    "bicep",
    "capnp",
    "thrift",
    "prisma",
    "pkl",
    "vala",
    "ninja",
    "git_config",
    "gitattributes",
    "git_rebase",
    "purescript",
    "idris",
    "c3",
    "smithy",
    "typespec",
    "hocon",
    "textproto",
    "ron",
    "ledger",
    "beancount",
    "elvish",
    "slint",
    "groq",
    "vrl",
    "ql",
    "gdshader",
    "ispc",
    "caddy",
    "gn",
    "vento",
    "hack",
    "hare",
    "inko",
    "pony",
    "roc",
    "wing",
    "fennel",
    "eex",
    "glimmer",
    "htmldjango",
    "gotmpl",
    "vimdoc",
    "rnoweb",
    "gomod",
    "gowork",
    "gosum",
    "puppet",
    "zsh",
    "kconfig",
    "circom",
    "arduino",
    "bitbake",
    "devicetree",
    "fidl",
    "idl",
    "janet_simple",
    "kcl",
    "linkerscript",
    "rbs",
    "slang",
    "sourcepawn",
    "squirrel",
    "sproto",
    "ssh_config",
    "systemtap",
    "tiger",
    "vhs",
    "xresources",
    "robots_txt",
    "desktop",
    "authzed",
    "bass",
    "brightscript",
    "cairo",
    "bpftrace",
    "cooklang",
    "corn",
    "faust",
    "firrtl",
    "gap",
    "gnuplot",
    "goctl",
    "godot_resource",
    "gren",
    "hyprlang",
    "kos",
    "liquidsoap",
    "nqc",
    "rasi",
    "requirements",
    "robot",
    "typoscript",
    "wgsl_bevy",
    "qmldir",
    "agda",
    "angular",
    "apex",
    "bp",
    "chatito",
    "comment",
    "cpon",
    "disassembly",
    "doxygen",
    "dtd",
    "earthfile",
    "ebnf",
    "eds",
    "elsa",
    "enforce",
    "facility",
    "foam",
    "forth",
    "fsh",
    "func",
    "gaptst",
    "glimmer_javascript",
    "glimmer_typescript",
    "gpg",
    "gstlaunch",
    "haskell_persistent",
    "heex",
    "helm",
    "hoon",
    "ini",
    "javadoc",
    "jinja_inline",
    "jjdescription",
    "kitty",
    "koto",
    "kusto",
    "lalrpop",
    "leo",
    "luadoc",
    "luap",
    "luau",
    "m68k",
    "markdown_inline",
    "menhir",
    "nim_format_string",
    "nu",
    "objdump",
    "ocaml_interface",
    "ocamllex",
    "passwd",
    "pem",
    "php_only",
    "phpdoc",
    "pioasm",
    "po",
    "poe_filter",
    "printf",
    "psv",
    "pymanifest",
    "ralph",
    "re2c",
    "readline",
    "rifleconf",
    "runescript",
    "scfg",
    "scheme",
    "sflog",
    "snakemake",
    "snl",
    "soql",
    "sosl",
    "strace",
    "styled",
    "supercollider",
    "superhtml",
    "surface",
    "sway",
    "sxhkdrc",
    "t32",
    "tablegen",
    "tact",
    "teal",
    "templ",
    "tera",
    "terraform",
    "tlaplus",
    "todotxt",
    "tsv",
    "tsx",
    "turtle",
    "udev",
    "ungrammar",
    "unison",
    "usd",
    "uxntal",
    "wit",
    "wxml",
    "xcompose",
    "yang",
    "yuck",
    "ziggy",
    "ziggy_schema",
]

# 语法之间的查询继承：子语法的 highlights.scm 只写自己独有的节点，
# 通用部分（关键字/注释/数字/字符串）在父语法里。这里按 nvim-treesitter 的
# 继承关系把父查询拼在前面（父在前，子在后；后写的捕获会覆盖先写的）。
PARENTS = {
    "cpp": ["c"],
    "typescript": ["javascript"],
    # cuda 的 highlights.scm 头部写了 "; inherits: cpp"，本身只有 3 条规则
    "cuda": ["cpp"],
}

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GRAMMAR_DIR = os.path.join(ROOT, "third_party", "grammars")
OUT_PATH = os.path.join(ROOT, "src", "ts", "TsQueries.h")

HEADER = """// 本文件由 tools/gen_ts_queries.py 自动生成，请勿手工编辑。
// 数据来源：third_party/grammars/tree-sitter-*/queries/highlights.scm
#pragma once

struct STsQueryEntry
{
    const char* pszLang;  // tree-sitter 语法名
    const char* pszQuery; // highlights.scm 内容
};

static const STsQueryEntry g_tsQueries[] = {
"""


def read_query(lang, seen=None):
    """读取某语法的 highlights.scm，并把继承的父查询拼在前面。"""
    if seen is None:
        seen = set()
    if lang in seen:
        return ""
    seen.add(lang)
    text = ""
    for parent in PARENTS.get(lang, []):
        text += read_query(parent, seen)
    path = os.path.join(GRAMMAR_DIR, "tree-sitter-" + lang, "queries", "highlights.scm")
    if os.path.exists(path):
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text += "; ---- tree-sitter-%s ----\n" % lang + f.read() + "\n"
    return text


def cpp_literals(text, limit=8000):
    """把长查询拆成多个相邻的 C++ raw string 字面量。

    MSVC 对「单个字符串字面量」有约 16 KB 上限（C2026）。C++ 相邻字面量会在
    编译期自动拼接，所以切成若干段写出去即可，语义完全不变。

    必须按**字符**而不是按行切：racket 的 highlights.scm 里有一条 36 KB 的
    `#match?` 正则写在同一行，按行切根本切不动，照样触发 C2026。
    这里按 UTF-8 字节数累加，保证不切断多字节字符。
    """
    chunks, cur, nbytes = [], [], 0
    for ch in text:
        b = len(ch.encode("utf-8"))
        if cur and nbytes + b > limit:
            chunks.append("".join(cur))
            cur, nbytes = [ch], b
        else:
            cur.append(ch)
            nbytes += b
    if cur or not chunks:
        chunks.append("".join(cur))
    for c in chunks:
        if ')TSQ"' in c:
            raise ValueError("raw string delimiter conflict in chunk")
    return "\n     ".join('R"TSQ(%s)TSQ"' % c for c in chunks)


def main() -> int:
    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    parts = [HEADER]
    missing = []
    for lang in LANGS:
        path = os.path.join(GRAMMAR_DIR, "tree-sitter-" + lang, "queries", "highlights.scm")
        if not os.path.exists(path):
            missing.append(path)
            continue
        text = read_query(lang)
        if ')TSQ"' in text:
            print("raw string delimiter conflict in " + path, file=sys.stderr)
            return 1
        parts.append('    {"%s",\n     %s},\n' % (lang, cpp_literals(text)))
    parts.append("};\n\nstatic const int g_nTsQueryCount = "
                 "(int)(sizeof(g_tsQueries) / sizeof(g_tsQueries[0]));\n")

    with open(OUT_PATH, "w", encoding="utf-8", newline="\n") as f:
        f.write("".join(parts))

    print("wrote " + OUT_PATH)
    if missing:
        print("WARNING: missing grammar queries:", file=sys.stderr)
        for p in missing:
            print("  " + p, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
