# -*- coding: utf-8 -*-
"""实机高亮验证：逐个用 CodeEditor2 打开样例，截图统计编辑区的彩色像素种类。

原理：浅色主题下注释=绿、关键字=蓝、函数=紫、类型=青……纯文本只有黑字，
所以「彩色像素种类数」能客观判断高亮是否真的生效（不靠肉眼看截图）。

依赖 Pillow（本机可用 C:/Python311/python.exe）。必须在**后台任务**里运行。

重要：抓图逻辑必须**内联在本进程**，不能派生 `capture.py` 子进程。
沙箱给每个子进程隔离窗口站——父进程 Popen 出来的 GUI 窗口，
另一个子进程用 EnumWindows 是看不到的（2026-11-05 踩过，表现为
`window not found` 但进程活着）。同一进程内枚举则完全正常。

用法（在 CodeEditor2 目录下）：
    C:/Python311/python.exe tools/verify_highlight.py            # 全部语言
    C:/Python311/python.exe tools/verify_highlight.py dart perl  # 只测指定语言
"""
import ctypes
import os
import shutil
import subprocess
import sys
import time
from collections import Counter
from ctypes import wintypes as wt

from PIL import Image, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "build", "bin", "CodeEditor2.exe")
SAMPLES = os.path.join(ROOT, "tools", "samples")
TMP = os.path.join(ROOT, ".tmp_dl", "gui_samples")
SHOTS = os.path.join(ROOT, ".tmp_dl", "shots")

user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32
user32.SetProcessDPIAware()
PW_RENDERFULLCONTENT = 0x00000002
SRCCOPY = 0x00CC0020


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [
        ("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG),
        ("biPlanes", wt.WORD), ("biBitCount", wt.WORD),
        ("biCompression", wt.DWORD), ("biSizeImage", wt.DWORD),
        ("biXPelsPerMeter", wt.LONG), ("biYPelsPerMeter", wt.LONG),
        ("biClrUsed", wt.DWORD), ("biClrImportant", wt.DWORD),
    ]


class BITMAPINFO(ctypes.Structure):
    _fields_ = [("bmiHeader", BITMAPINFOHEADER), ("bmiColors", wt.DWORD * 3)]


# 语言 -> 带正确扩展名的样例文件名（扩展名决定语言的自动识别）
EXTS = {
    "dart": "sample.dart", "elixir": "sample.ex", "perl": "sample.pl",
    "r": "sample.r", "fsharp": "sample.fs", "clojure": "sample.clj",
    "less": "sample.less", "graphql": "sample.graphql", "latex": "sample.tex",
    "typst": "sample.typ", "nix": "sample.nix", "meson": "meson.build",
    "just": "justfile", "systemverilog": "sample.sv", "wgsl": "sample.wgsl",
    # 第三批
    "matlab": "sample.matlab", "jsdoc": "sample.jsdoc", "regex": "sample.regex",
    "erlang": "sample.erl", "nim": "sample.nim", "d": "sample.d",
    "ada": "sample.adb", "fortran": "sample.f90", "groovy": "sample.groovy",
    "solidity": "sample.sol", "gleam": "sample.gleam", "commonlisp": "sample.lisp",
    "racket": "sample.rkt", "elm": "sample.elm", "rescript": "sample.res",
    "astro": "sample.astro", "rst": "sample.rst", "mermaid": "sample.mmd",
    "json5": "sample.json5", "starlark": "sample.star", "nginx": "nginx.conf",
    "rego": "sample.rego", "vhdl": "sample.vhd", "hlsl": "sample.hlsl",
    "gdscript": "sample.gd", "swift": "sample.swift",
    # 第四批
    "pascal": "sample.pas", "crystal": "sample.cr", "v": "sample.vlang",
    "odin": "sample.odin", "tcl": "sample.tcl", "awk": "sample.awk",
    "fish": "sample.fish", "jinja": "sample.jinja", "pug": "sample.pug",
    "twig": "sample.twig", "liquid": "sample.liquid", "org": "sample.org",
    "dot": "sample.dot", "djot": "sample.djot", "bibtex": "sample.bib",
    "kdl": "sample.kdl", "cue": "sample.cue", "dhall": "sample.dhall",
    "jsonnet": "sample.jsonnet", "editorconfig": ".editorconfig",
    "gitcommit": "commit_editmsg", "gitignore": ".gitignore",
    "http": "sample.http", "hurl": "sample.hurl", "cuda": "sample.cu",
    "llvm": "sample.ll", "asm": "sample.asm", "promql": "sample.promql",
    # 第五批
    "bicep": "sample.bicep", "capnp": "sample.capnp", "thrift": "sample.thrift",
    "pkl": "sample.pkl", "qmljs": "sample.qml", "smali": "sample.smali",
    "prisma": "sample.prisma", "jq": "sample.jq", "sparql": "sample.rq",
    "prql": "sample.prql", "ninja": "build.ninja", "vala": "sample.vala",
    "nasm": "sample.nasm", "mlir": "sample.mlir", "git_config": ".gitconfig",
    "gitattributes": ".gitattributes", "git_rebase": "git-rebase-todo",
    "blade": "sample.blade", "embedded_template": "sample.erb",
    "razor": "sample.razor", "slim": "sample.slim", "hjson": "sample.hjson",
    "nickel": "sample.ncl",
    # 第六批
    "purescript": "sample.purs", "idris": "sample.idr", "c3": "sample.c3",
    "smithy": "sample.smithy", "typespec": "sample.tsp", "hocon": "sample.hocon",
    "textproto": "sample.textproto", "ron": "sample.ron", "ledger": "sample.ledger",
    "beancount": "sample.beancount", "elvish": "sample.elv", "slint": "sample.slint",
    "groq": "sample.groq", "vrl": "sample.vrl", "ql": "sample.ql",
    "gdshader": "sample.gdshader", "ispc": "sample.ispc", "caddy": "caddyfile",
    "gn": "sample.gn", "vento": "sample.vto",
    # 第七批
    "hack": "sample.hack", "hare": "sample.ha", "inko": "sample.inko",
    "pony": "sample.pony", "roc": "sample.roc", "wing": "sample.w",
    "fennel": "sample.fnl", "eex": "sample.eex", "glimmer": "sample.hbs",
    "htmldjango": "sample.django", "gotmpl": "sample.gotmpl",
    "vimdoc": "sample.vimdoc", "rnoweb": "sample.rnw", "gomod": "go.mod",
    "gowork": "go.work", "gosum": "go.sum", "puppet": "sample.puppet",
    "zsh": "sample.zsh", "kconfig": "kconfig", "circom": "sample.circom",
    # 第八批
    "arduino": "sample.ino", "bitbake": "sample.bb", "devicetree": "sample.dts",
    "fidl": "sample.fidl", "idl": "sample.idl", "janet_simple": "sample.janet",
    "kcl": "sample.kcl", "linkerscript": "sample.ld", "rbs": "sample.rbs",
    "slang": "sample.slang", "sourcepawn": "sample.sp", "squirrel": "sample.nut",
    "sproto": "sample.sproto", "ssh_config": "sample.sshconfig",
    "systemtap": "sample.stp", "tiger": "sample.tig", "vhs": "sample.tape",
    "xresources": "sample.xresources", "robots_txt": "robots.txt",
    "desktop": "sample.desktop",
    # 第九批
    "authzed": "sample.authzed", "bass": "sample.bass",
    "brightscript": "sample.brs", "cairo": "sample.cairo",
    "bpftrace": "sample.bt", "cooklang": "sample.cook",
    "corn": "sample.corn", "faust": "sample.dsp",
    "firrtl": "sample.fir", "gap": "sample.g",
    "gnuplot": "sample.gp", "goctl": "sample.api",
    "godot_resource": "sample.tres", "gren": "sample.gren",
    "hyprlang": "sample.hypr", "kos": "sample.kos",
    "liquidsoap": "sample.liq", "nqc": "sample.nqc",
    "rasi": "sample.rasi", "requirements": "requirements.txt",
    "robot": "sample.robot", "typoscript": "sample.typoscript",
    "wgsl_bevy": "sample.wgslb", "qmldir": "qmldir",
    # 第十批（102 种）
    "agda": "sample.agda",
    "angular": "sample.ng",
    "apex": "sample.apex",
    "bp": "sample.bp",
    "chatito": "sample.chatito",
    "comment": "sample.comment",
    "cpon": "sample.cpon",
    "disassembly": "sample.disasm",
    "doxygen": "sample.dox",
    "dtd": "sample.dtd",
    "earthfile": "Earthfile",
    "ebnf": "sample.ebnf",
    "eds": "sample.eds",
    "elsa": "sample.elsa",
    "enforce": "sample.enforce",
    "facility": "sample.facility",
    "foam": "sample.foam",
    "forth": "sample.fth",
    "fsh": "sample.fsh",
    "func": "sample.func",
    "gaptst": "sample.gaptst",
    "glimmer_javascript": "sample.gjs2",
    "glimmer_typescript": "sample.gts2",
    "gpg": "gpg.conf",
    "gstlaunch": "sample.gstlaunch",
    "haskell_persistent": "sample.hspersistent",
    "heex": "sample.heexx",
    "helm": "sample.helm",
    "hoon": "sample.hoon",
    "ini": "sample.ini2",
    "javadoc": "sample.javadoc",
    "jinja_inline": "sample.jinjai",
    "jjdescription": "sample.jjdescription",
    "kitty": "kitty.conf",
    "koto": "sample.koto",
    "kusto": "sample.kusto",
    "lalrpop": "sample.lalrpop",
    "leo": "sample.leo",
    "luadoc": "sample.luadoc",
    "luap": "sample.luap",
    "luau": "sample.luau",
    "m68k": "sample.m68k",
    "markdown_inline": "sample.mdinline",
    "menhir": "sample.mly",
    "nim_format_string": "sample.nfs",
    "nu": "sample.nu",
    "objdump": "sample.objdump",
    "ocaml_interface": "sample.ocamli",
    "ocamllex": "sample.mll",
    "passwd": "passwd",
    "pem": "sample.pem",
    "php_only": "sample.phpo",
    "phpdoc": "sample.phpdoc",
    "pioasm": "sample.pio",
    "po": "sample.po",
    "poe_filter": "sample.filter",
    "printf": "sample.printf",
    "psv": "sample.psv",
    "pymanifest": "MANIFEST.in",
    "ralph": "sample.ralph",
    "re2c": "sample.re2c",
    "readline": "inputrc",
    "rifleconf": "rifle.conf",
    "runescript": "sample.runescript",
    "scfg": "sample.scfg",
    "scheme": "sample.scheme",
    "sflog": "sample.sflog",
    "snakemake": "Snakefile",
    "snl": "sample.snl",
    "soql": "sample.soql",
    "sosl": "sample.sosl",
    "strace": "sample.strace",
    "styled": "sample.styled",
    "supercollider": "sample.scd",
    "superhtml": "sample.superhtml",
    "surface": "sample.surface",
    "sway": "sample.sw",
    "sxhkdrc": "sxhkdrc",
    "t32": "sample.t32",
    "tablegen": "sample.td",
    "tact": "sample.tact",
    "teal": "sample.tl",
    "templ": "sample.templ",
    "tera": "sample.tera",
    "terraform": "sample.terraform",
    "tlaplus": "sample.tla",
    "todotxt": "todo.txt",
    "tsv": "sample.tab",
    "tsx": "sample.mtsx",
    "turtle": "sample.ttl",
    "udev": "sample.udev",
    "ungrammar": "sample.ungram",
    "unison": "sample.u",
    "usd": "sample.usd",
    "uxntal": "sample.tal",
    "wit": "sample.wit",
    "wxml": "sample.wxml",
    "xcompose": "XCompose",
    "yang": "sample.yang",
    "yuck": "sample.yuck",
    "ziggy": "sample.ziggy",
    "ziggy_schema": "sample.ziggy-schema",
}


def find_window(timeout=15.0):
    """只认 SOUI4HOST 主窗口：资源管理器窗口标题里也可能含 CodeEditor2 路径。"""
    end = time.time() + timeout
    while time.time() < end:
        found = []

        @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
        def cb(hwnd, _):
            if not user32.IsWindowVisible(hwnd):
                return True
            n = user32.GetWindowTextLengthW(hwnd)
            if n <= 0:
                return True
            buf = ctypes.create_unicode_buffer(n + 1)
            user32.GetWindowTextW(hwnd, buf, n + 1)
            cls = ctypes.create_unicode_buffer(64)
            user32.GetClassNameW(hwnd, cls, 64)
            if cls.value == "SOUI4HOST" and " - CodeEditor2" in buf.value:
                found.append((hwnd, buf.value))
            return True

        user32.EnumWindows(cb, 0)
        if found:
            return found[0]
        time.sleep(0.3)
    return (None, None)


def grab(hwnd):
    """PrintWindow(PW_RENDERFULLCONTENT)，失败回退 BitBlt 窗口 DC。"""
    rect = wt.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(rect))
    w = rect.right - rect.left
    h = rect.bottom - rect.top
    if w <= 0 or h <= 0:
        raise RuntimeError("bad window rect")
    hdc = user32.GetWindowDC(hwnd)
    mdc = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mdc, bmp)
    try:
        if not user32.PrintWindow(hwnd, mdc, PW_RENDERFULLCONTENT):
            gdi32.BitBlt(mdc, 0, 0, w, h, hdc, 0, 0, SRCCOPY)
        bi = BITMAPINFO()
        bi.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bi.bmiHeader.biWidth = w
        bi.bmiHeader.biHeight = -h
        bi.bmiHeader.biPlanes = 1
        bi.bmiHeader.biBitCount = 32
        bi.bmiHeader.biCompression = 0
        buf = ctypes.create_string_buffer(w * h * 4)
        gdi32.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bi), 0)
        return Image.frombuffer("RGBA", (w, h), buf, "raw", "BGRA", 0, 1).convert("RGB")
    finally:
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(mdc)
        user32.ReleaseDC(hwnd, hdc)


def colored_set(png):
    """返回编辑区里「彩色」像素的颜色集合（用于和纯文本对照做差集）。"""
    im = Image.open(png).convert("RGB")
    diff = ImageChops.difference(im, Image.new("RGB", im.size, (0, 0, 0)))
    bbox = diff.getbbox()  # 裁掉 PrintWindow 的 DPI 黑边
    if bbox:
        im = im.crop(bbox)
    w, h = im.size
    if w < 300 or h < 200:
        return set()
    crop = im.crop((55, 100, w - 30, h - 40))
    cnt = Counter(crop.getdata())
    return set(c for c, n in cnt.items() if max(c) - min(c) > 40 and n >= 4)


def shoot(tag, path):
    subprocess.run(["taskkill", "/F", "/IM", "CodeEditor2.exe"],
                   capture_output=True)
    time.sleep(0.3)
    subprocess.Popen([EXE, os.path.abspath(path)], cwd=os.path.dirname(EXE))
    hwnd, _title = find_window()
    if not hwnd:
        print("%-20s WINDOW_NOT_FOUND" % tag, flush=True)
        return None
    user32.ShowWindow(hwnd, 9)
    user32.SetForegroundWindow(hwnd)
    time.sleep(1.2)
    try:
        img = grab(hwnd)
    except Exception as e:
        print("%-20s GRAB_FAIL %s" % (tag, e), flush=True)
        return None
    png = os.path.join(SHOTS, tag + ".png")
    img.save(png)
    return png


def main():
    os.makedirs(TMP, exist_ok=True)
    os.makedirs(SHOTS, exist_ok=True)
    for lang, fname in EXTS.items():
        src = os.path.join(SAMPLES, lang + ".txt")
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(TMP, fname))
    control = os.path.join(TMP, "control.txt")
    shutil.copy2(os.path.join(SAMPLES, "dart.txt"), control)

    names = [a for a in sys.argv[1:] if a in EXTS] or list(EXTS)
    p = shoot("control", control)
    # 编辑器自身有选区蓝/当前行浅蓝，先记下来做基线，只看「多出来的语法色」。
    baseline = colored_set(p) if p else set()
    print("control (plain text): %d UI colors as baseline" % len(baseline),
          flush=True)

    print("%-20s %8s" % ("language", "syntax colors"), flush=True)
    ok = []
    for lang in names:
        p = shoot(lang, os.path.join(TMP, EXTS[lang]))
        if not p:
            continue
        n = len(colored_set(p) - baseline)
        print("%-20s %8d%s" % (lang, n, "  OK" if n >= 1 else "  <-- CHECK"),
              flush=True)
        if n >= 1:
            ok.append(lang)
        if lang == "dart":
            Image.open(p).save(os.path.join(ROOT, "screenshot_new_langs.png"))
    print("\nHIGHLIGHT OK: %d/%d  %s" % (len(ok), len(names), " ".join(ok)), flush=True)
    return 0 if len(ok) == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
