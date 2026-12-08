# CodeEditor2 — A SOUI4 + tree-sitter Text Editor

English | [中文](README_CN.md)

A text / code editor that looks exactly like its sibling [CodeEditor](https://github.com/kpld/CodeEditor), but with the syntax-highlighting engine swapped out: instead of Scintilla's lexers, documents are parsed by **[tree-sitter](https://tree-sitter.github.io/tree-sitter/)** into a real syntax tree, and highlighting follows the tree structure. The feature set is modelled on Notepad++ — multi-tab editing, find & replace, encoding / line-ending conversion, line operations, light & dark themes, session restore — and the language table covers **322 languages**.

- **UI framework:** [SOUI4](https://github.com/soui4/soui) (cross-platform C++ DirectUI framework; [Gitee mirror](https://gitee.com/setoutsoft/soui4) for users in China), compiled from source
- **Text engine:** Scintilla, as bundled with SOUI4 (`SScintillaView`, HWND-less rendering)
- **Highlighting:** tree-sitter (C runtime + one grammar per language)

![CodeEditor2 main window](screenshot.png)

| Dark theme | Python |
| --- | --- |
| ![dark](screenshot_dark.png) | ![python](screenshot_python.png) |

| HTML | Go |
| --- | --- |
| ![html](screenshot_html.png) | ![go](screenshot_go.png) |

| JSON | Find / Replace |
| --- | --- |
| ![json](screenshot_json.png) | ![find](screenshot_find.png) |

An 8 MB C++ file (background parsing + visible-region styling — highlighting is there as soon as the file opens):

![8MB file](screenshot_big8.png)

---

## 1. CodeEditor vs. CodeEditor2

| | CodeEditor | CodeEditor2 |
| --- | --- | --- |
| Appearance / layout / skins | the reference | pixel-for-pixel identical (same `uires`, only the title differs) |
| Highlighting | Scintilla lexers (`SCI_SETLEXERLANGUAGE` + keyword tables) | **tree-sitter syntax trees** (`SCLEX_CONTAINER` + highlight queries) |
| Language definitions | 25 languages, each with a hand-written keyword and style table | **322 languages**, each just "grammar name + extensions + comment tokens"; styles are decided centrally by capture role |
| Folding | computed by the lexer as a side effect | computed from the syntax tree (currently disabled, see §8) |
| Size | 0.89 MB exe, lexers compiled in | 1.76 MB exe + per-language grammar libraries under `grammars/` (≈ 260 MB for all 322, loaded on demand) |

The payoff: adding a language means dropping in a grammar and adding one table row — no keyword tables, no `SCE_*` style numbers to manage — and highlighting is structure-aware, so a keyword inside a string or comment is never coloured as code.

## 2. Features

- **Files:** new / open / reload / save / save as / save all / close / close all / close others / open containing folder
- **Editing:** undo / redo, cut / copy / paste, duplicate / delete / move current line, toggle line & block comments, upper / lower case, indent / unindent, trim trailing whitespace
- **Search:** find & replace (case-sensitive / whole-word / regex), find next / previous, mark all, go to line
- **View:** line numbers, show / hide toolbar & status bar, word wrap, visible whitespace, indent guides, current-line highlight, zoom, light / dark themes, fullscreen (code folding is temporarily disabled, see §8)
- **Encodings:** UTF-8, UTF-8 with BOM, ANSI (local code page), UTF-16 LE / BE; line endings CRLF / LF / CR, convertible both ways
- **Tabs & session:** multi-tab with unsaved-changes markers; status bar shows line/column, selection, length, encoding, line ending, language, insert/overwrite mode and zoom; open files, window position and view options are restored on restart (`CodeEditor2.ini`)
- **Command line:** `CodeEditor2.exe a.cpp b.py` opens several files at once (as in Notepad++, command-line files suppress session restore)
- **Drag & drop:** drop files from Explorer/Finder onto the window to open them; already-open files just switch to their tab, folders are ignored
- **Floating overlay scrollbars** (Win11 style): they overlay the text instead of taking layout space
- **UI languages:** Chinese / English, switchable at runtime from the View menu

## 3. How the Highlighting Works

### 3.1 Scintilla in container mode

Scintilla's model is "the lexer does the colouring". To hand colouring to tree-sitter, the lexer is replaced with the container:

```cpp
SendEditor(SCI_SETLEXER, SCLEX_CONTAINER, 0);
```

The engine then owns no lexer at all:

1. When a region is unstyled, it fires `SCN_STYLENEEDED`;
2. we compute styles and write them back with `SCI_STARTSTYLING` + `SCI_SETSTYLING`, starting at `endStyled`;
3. once styling reaches the end of the document the engine stops asking — until the next real edit moves `endStyled` back to the edit point.

(One gotcha worth writing down: the `mask` argument of `SCI_STARTSTYLING` must be non-zero — here `0x1f`, 5 style bits — otherwise the style bytes are silently not written and "nothing changes".)

### 3.2 Thread model: parsing in the background, styling only the visible region

The key to large files is not raw parse speed, it is keeping heavy work off the UI thread. The work is split in two:

```
        UI thread                                Worker thread (TsParseWorker)
┌────────────────────────────┐          ┌──────────────────────────────────┐
│ text mirror + line numbers │  submit  │ ts_parser_parse_string(old tree) │
│ every edit → ts_tree_edit  │ ───────► │   ↑ incremental: only the        │
│                            │ snapshot │     changed region is re-parsed  │
│ styling: visible region    │ ◄─────── │ fold computation (from the tree) │
│ only (SCN_STYLENEEDED's    │  poll    │                                  │
│ end point ≈ end of view)   │          │ output: {new tree, fold levels}  │
└────────────────────────────┘          └──────────────────────────────────┘
```

- **Submissions overwrite:** if the user keeps typing, a newer submission discards a queued older one — natural back-pressure, no task pile-up.
- **Trees are handed over with `ts_tree_copy`** (an O(1) refcount bump): the UI keeps styling from the old tree while the worker incrementally re-parses its own copy.
- **Styling covers only the visible region:** `SCN_STYLENEEDED`'s end point is normally the end of the view, so each styling pass runs `ts_query_cursor_set_byte_range` over a few KB, even in a 4 MB file.
- **Edits are applied synchronously** to the text mirror and the UI-side tree (`ts_tree_edit`) on every `SCN_MODIFIED`, so styling stays positionally correct before the new tree arrives. Line/column lookups are asked of the engine (`SCI_LINEFROMPOSITION`) instead of maintaining a line-offset table — scanning 200k line starts per keystroke would cost milliseconds by itself.
- **Results are polled** on a 30 ms timer; a fresh tree triggers a fold refresh and a re-style of the visible region.

### 3.3 Incremental parsing: when *not* to be incremental

Real incremental parsing has two preconditions: the old tree has been `ts_tree_edit`-ed to match the current text, and it is passed back into `ts_parser_parse_string`. tree-sitter then reuses untouched subtrees, and a keystroke typically re-parses a line or two.

Undo/redo and whole-document replacement (`SCI_SETTEXT`, encoding conversion, trim-trailing-whitespace) take the other path: if a single change exceeds 1 MB, or the mirror length disagrees with the document, the old tree is thrown away and the document is re-parsed from scratch. Guessing the edit range and getting it wrong would leave the tree silently misaligned — much worse than a few extra milliseconds.

### 3.4 Predicate evaluation (deciding which identifiers are constants)

Highlight queries lean heavily on predicates, e.g. in the C grammar:

```scheme
((identifier) @constant (#match? @constant "^[A-Z][A-Z\\d_]*$"))
```

tree-sitter parses predicates but does **not** evaluate them — the host must. Without evaluation, that rule colours *every* identifier as a constant (`@variable` and `@constant` both match, and sort order decides). `TsHighlighter.cpp` implements:

| Predicate | Meaning |
| --- | --- |
| `#match?` / `#not-match?` | capture text matches a regex (`std::regex`; a rule whose regex fails to compile is left unfiltered) |
| `#eq?` / `#not-eq?` | capture text equality |
| `#any-of?` / `#not-any-of?` | capture text is (not) in a given set |
| anything else (`#set!`, …) | ignored — does not affect styling |

With this in place, `MAX_ITEMS` gets the constant colour and `m_size` stays a variable, matching Notepad++'s feel.

### 3.5 Fault-tolerant query compilation

A grammar's bundled `highlights.scm` is not always in sync with the grammar itself (node types get renamed), and `ts_query_new()` fails the *whole* query if a single pattern is invalid — the symptom is "this language has no colours at all". `BuildQuery()` therefore works in two passes:

1. compile the query as-is;
2. if that fails, split it into top-level expressions, test-compile each one, drop the ones that fail, and compile the survivors together.

The number of skipped patterns is written to the debug output, so an out-of-date pattern is easy to track down.

### 3.6 Performance and thresholds

Full-document parse times (`tools/bench`, C++ grammar, development machine):

| File size | Full parse | Syntax nodes |
| --- | --- | --- |
| 1 MB | 148 ms | 181 k |
| 2 MB | 296 ms | 362 k |
| 4 MB | 584 ms | 724 k |
| 8 MB | 1,136 ms | 1,447 k |

All of that happens on the worker thread, so it only affects *when* highlighting appears, never typing. Measured input latency (synchronous `WM_CHAR`, returns after the UI has processed it):

| File | Per character |
| --- | --- |
| 8 KB (demo.cpp) | < 1 ms |
| 4 MB | ~15 ms |
| 8 MB | ~14 ms |

Curiously, switching the language to plain text (no tree-sitter at all) still costs ~11 ms/char on a 4 MB file — most of that latency is Scintilla's own insert/reflow cost on large documents; tree-sitter adds only ~4–5 ms.

The highlight threshold `kMaxHighlightBytes` is currently **32 MB**, mainly to bound syntax-tree memory (≈ 180 k nodes per MB). Beyond it there is no highlighting and no folding; editing, search and encoding conversion work as usual.

## 4. Project Layout

```
CodeEditor2/
├─ build.bat                  # one-shot Windows build (Ninja + hand-rolled MSVC env)
├─ CMakeLists.txt
├─ soui4/                     # SOUI4 sources (fetched, see §5)
├─ tools/
│  ├─ fetch_grammars.py       # batch grammar fetcher (rejects ABI > 15)
│  ├─ sync_languages.py       # LANGS table = single source of truth for the language list
│  ├─ gen_ts_queries.py       # packs every highlights.scm into src/ts/TsQueries.h
│  ├─ capture.py              # screenshot helper for self-checks
│  ├─ build_check_queries.bat # builds the query self-check tool
│  ├─ verify_*.py             # per-feature verification scripts
│  ├─ bench/                  # parse-time benchmark (ts_bench.c + bench.bat)
│  └─ samples/                # per-language sample files for highlight checks
├─ src/
│  ├─ App.cpp                 # entry point (registers the codeeditor control)
│  ├─ MainWnd*.cpp/.h         # main window: tabs, menu command dispatch, config/session
│  ├─ CodeEditorCtrl.cpp/.h   # the editor control: language/theme/folding/find/line ops
│  ├─ LangDef.cpp/.h          # language table (grammar name + extensions + comment tokens)
│  ├─ Theme.cpp/.h            # light/dark themes (capture role -> colour)
│  ├─ Document.cpp/.h         # document model: encoding, line endings, modified flag
│  ├─ EncodingUtil.cpp/.h     # encoding detection and conversion
│  ├─ FindReplaceDlg / InputDlg / AboutWnd
│  └─ ts/                     # ★ the tree-sitter integration layer
│     ├─ TsLanguages.cpp/.h   # grammar library registry (on-demand loading) + query lookup
│     ├─ TsParseWorker.cpp/.h # worker thread (incremental parse + fold computation)
│     ├─ TsHighlighter.cpp/.h # UI side: text mirror, visible-region styling, fold cache
│     ├─ TsFold.cpp/.h        # syntax tree -> per-line fold levels
│     └─ TsQueries.h          # generated: all highlight queries, embedded
├─ uires/                     # layouts / skins / menus / icons (shared with CodeEditor)
└─ third_party/
   ├─ tree-sitter/            # tree-sitter runtime (lib/src/lib.c amalgamation)
   └─ grammars/tree-sitter-*/ # the 322 grammars (parser.c / scanner.c / queries)
```

## 5. Building

This repository does **not** vendor its dependencies; fetch them first:

```bash
# 1) SOUI4 into soui4/ (project root)
git clone https://github.com/soui4/soui.git soui4
# In China, use the Gitee mirror instead (same code base):
# git clone https://gitee.com/setoutsoft/soui4.git soui4
# swinx (the non-Windows backend) is a submodule whose upstream gitlink has
# been force-pushed away; if `git submodule update --init` reports
# "not our ref", init it manually: git init soui4/swinx, fetch master, checkout.

# 2) tree-sitter runtime into third_party/tree-sitter/
git clone https://github.com/tree-sitter/tree-sitter.git third_party/tree-sitter

# 3) Grammars into third_party/grammars/tree-sitter-<lang>/
python tools/fetch_grammars.py   # fetches only the missing ones; --force refetches all
```

Then build:

```bat
:: Windows (VS 2022) — or run the CMake commands below with the VS generator
build.bat            :: Release
build.bat Debug
```

```bash
# Linux / macOS
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor2 -j$(nproc)
# Outputs: build/bin/CodeEditor2, build/bin/grammars/ts-*.so,
#          build/bin/soui-sys-resource.zip, build/bin/uires/
```

Ubuntu/Debian build dependencies: `ninja-build cmake pkg-config libxcb1-dev libxcb-render0-dev libgl1-mesa-dev libglu1-mesa-dev freeglut3-dev uuid-dev libasound2-dev libfontconfig1-dev libfreetype-dev libxkbcommon-dev libdbus-1-dev` (cairo / freetype / fontconfig / xkbcommon / dbus themselves are vendored inside swinx).

Three manually-triggered CI workflows live in `.github/workflows/` (`win-vs2022-x86_64`, `linux-x86_64`, `linux-arm64`); they fetch soui4/swinx fresh from upstream rather than using any in-repo copy.

Build outputs (Windows):

```
build\bin\CodeEditor2.exe        1.76 MB   main program (tree-sitter runtime included)
build\bin\grammars\ts-*.dll      ≈ 260 MB  all 322 grammars, loaded on demand
build\bin\uires\                           layouts / skins / menus / icons
build\bin\soui4.dll, render-skia.dll …     SOUI4 runtime
```

Notes:

- The first build compiles all of SOUI4 plus 322 grammar libraries (≈ 5–8 minutes); later builds are incremental.
- Close a running `CodeEditor2.exe` before rebuilding, or the link fails with `LNK1104`.
- **Don't judge success by `build.bat | tail`** — the pipe swallows the exit code. Use `set -o pipefail`, or look for `[ERROR] Build failed.`
- The set of grammars actually built is the `TS_GRAMMARS` list in `CMakeLists.txt`; configuration fails fast if any listed grammar's `src/parser.c` is missing. A grammar's `parser.c` ABI (`LANGUAGE_VERSION`) must be **13–15**; the runtime rejects anything outside that range at load time.

### 5.1 Why grammars are separate libraries (size)

A tree-sitter `parser.c` is a table-ised LR state machine: thousands of state-transition entries plus symbol and field tables, all static `int16`/`int32` arrays. All 322 grammars together are **≈ 260 MB of read-only data** — statically linked, the exe would be 100 MB-class. So each language is compiled into its own `ts-<name>.dll` / `.so` and loaded with `LoadLibrary` / `dlopen` the first time that language is used.

The largest ones (most are 100–500 KB):

| Grammar | Size | Grammar | Size |
| --- | --- | --- | --- |
| ts-systemverilog | 21.9 MB | ts-cuda | 6.7 MB |
| ts-verilog | 17.3 MB | ts-fortran | 6.3 MB |
| ts-fsharp | 10.9 MB | ts-crystal | 5.8 MB |
| ts-razor | 10.2 MB | ts-c-sharp | 5.6 MB |

(Verilog / SystemVerilog are huge because the grammar expands every keyword and operator into its own states.)

Total disk usage is unchanged (1.76 MB exe + 260 MB of grammars) — what it buys is:

1. **a light exe** — 1.76 MB, the same class as CodeEditor;
2. **trimmability** — delete the `ts-*.dll` files you don't need (dropping `ts-systemverilog.dll` alone saves 22 MB);
3. **on-demand loading** — plain-text editing loads nothing; opening a C++ file loads only its 3.3 MB library.

A missing grammar library degrades gracefully: the status bar shows "Plain Text", no highlighting, no crash.

## 6. Supported Languages (322)

The table grew from 45 to 322 languages in ten batches during November 2026; the final batch swept up every remaining compilable grammar in the nvim-treesitter registry. Five candidates were deliberately excluded: `ecma` / `html_tags` / `jsx` are injection-only query sets with no standalone grammar, `pod`'s repository ships no generated `parser.c`, and `c_sharp` is the same grammar as `c-sharp`.

Grouped for browsing (the in-app Language menu itself is an A–Z index, see below):

| Group | Languages (extensions) |
| --- | --- |
| C family / systems (12) | C `.c` · C++ `.cpp .hpp .cc .cxx .h .hh .hxx .ipp .ino` · C# `.cs` · Objective-C `.m .mm` · Java `.java` · Kotlin `.kt .kts` · Scala `.scala .sc` · Swift `.swift` · Go `.go` · Rust `.rs` · Zig `.zig` · F# `.fs .fsi .fsx .fsscript` |
| Scripting / dynamic (12) | JavaScript `.js .jsx .mjs .cjs` · TypeScript `.ts .tsx .mts .cts` · Python `.py .pyw .pyi` · Ruby `.rb .rake` `Gemfile` · PHP `.php .phtml` · Lua `.lua` · PowerShell `.ps1 .psm1 .psd1` · Shell `.sh .bash .zsh` · Perl `.pl .pm .t .pod` · R `.r .rmd .rdata` `.Rprofile` · Dart `.dart` · Groovy `.groovy .gvy .gradle` `build.gradle` |
| Functional / Lisp (12) | Haskell `.hs .lhs` · OCaml `.ml .mli` · Julia `.jl` · Clojure `.clj .cljs .cljc .edn` · Elixir `.ex .exs .heex` · Erlang `.erl .hrl .escript` · Elm `.elm` · Gleam `.gleam` · ReScript `.res .resi` · Common Lisp `.lisp .lsp .cl .asd` · Racket `.rkt .rktl .rktd .scrbl` · Nix `.nix` |
| More languages (12) | Nim `.nim .nims .nimble` · D `.d .di` · Ada `.adb .ads .ada` · Fortran `.f .for .f90 .f95 .f03 .f08` · MATLAB `.matlab` · Solidity `.sol` · GDScript `.gd` · Vim Script `.vim .vimrc` · Pascal `.pas .pp .dpr .lpr` · Crystal `.cr` · V `.vlang .vv` · Odin `.odin` |
| Web / frontend (12) | HTML `.html .htm .xhtml` · CSS `.css` · SCSS `.scss .sass` · Less `.less` · Vue `.vue` · Svelte `.svelte` · XML `.xml .xaml .svg .plist .xsl` · Astro `.astro` · JSDoc `.jsdoc` · GraphQL `.graphql .gql .graphqls` · Markdown `.md .markdown .mdown` · QML `.qml .qmltypes` |
| Templates / docs (12) | Jinja `.jinja .jinja2 .j2` · Pug `.pug .jade` · Twig `.twig` · Liquid `.liquid` · LaTeX `.tex .sty .cls .dtx` · Typst `.typ` · reStructuredText `.rst .rest` · Mermaid `.mmd .mermaid` · Org `.org` · Djot `.djot .dj` · DOT `.dot .gv` · BibTeX `.bib` |
| Data / config (12) | JSON `.json .jsonc` · YAML `.yml .yaml` · TOML `.toml` · SQL `.sql .ddl .dml` · INI `.ini .cfg .conf .properties` · CSV `.csv .tsv` · Diff `.diff .patch` · HCL / Terraform `.hcl .tf .tfvars` · JSON5 `.json5` · Nginx `.nginx` `nginx.conf` · Rego `.rego` · Starlark `.star .bzl` `BUILD.bazel` |
| Config / Git (12) | KDL `.kdl` · CUE `.cue` · Dhall `.dhall` · Jsonnet `.jsonnet .libsonnet` · EditorConfig `.editorconfig` · Git Commit `COMMIT_EDITMSG` · Git Ignore `.gitignore` · HTTP `.http` · Hurl `.hurl` · Regex `.regex` · HJSON `.hjson` · Nickel `.ncl` |
| Build / hardware (12) | Makefile `.mk` `Makefile` · Just `justfile` · CMake `.cmake` · Meson `meson.build` · Dockerfile `Dockerfile` · Protocol Buffers `.proto` · GLSL `.glsl .vert .frag .vs .geom .comp` · WGSL `.wgsl .wgpu` · HLSL `.hlsl .hlsli .fx .fxh` · Verilog `.v .vh .vp` · SystemVerilog `.sv .svh .vlog` · VHDL `.vhd .vhdl .vho` |
| Low-level / query (11) | TSQuery `.scm` · Tcl `.tcl .tk` · AWK `.awk .gawk` · Fish `.fish` · CUDA `.cu .cuh` · LLVM IR `.ll` · Assembly `.asm .s` · PromQL `.promql .prom` · MLIR `.mlir` · NASM `.nasm .nas` · Smali `.smali` |
| Templates / query (7) | Blade `.blade` · ERB/EJS `.erb .ejs` · Razor `.razor .cshtml` · Slim `.slim` · jq `.jq` · SPARQL `.rq .sparql` · PRQL `.prql` |
| Schema / Git (10) | Bicep `.bicep` · Cap'n Proto `.capnp` · Thrift `.thrift` · Prisma `.prisma` · Pkl `.pkl .pcl` · Vala `.vala .vapi` · Ninja `build.ninja` · Git Config `.gitconfig` · Git Attributes `.gitattributes` · Git Rebase `git-rebase-todo` |
| Batch 6 (20) | PureScript `.purs` · Idris `.idr` · C3 `.c3` · Smithy `.smithy` · TypeSpec `.tsp` · HOCON `.hocon` · TextProto `.textproto` · RON `.ron` · Ledger `.ledger` · Beancount `.beancount` · Elvish `.elv` · Slint `.slint` · GROQ `.groq` · VRL `.vrl` · QL `.ql` · GDShader `.gdshader` · ISPC `.ispc` · Caddyfile `Caddyfile` · GN `.gn .gni` · Vento `.vto` |
| Batch 7 (20) | Hack `.hack` · Hare `.ha` · Inko `.inko` · Pony `.pony` · Roc `.roc` · Wing `.w` · Fennel `.fnl` · EEx `.eex` · Glimmer `.hbs .handlebars` · Django HTML `.django` · Go Template `.gotmpl .tmpl` · Vimdoc `.vimdoc` · Rnoweb `.rnw` · Go Mod `go.mod` · Go Work `go.work` · Go Sum `go.sum` · Puppet `.puppet` · Zsh `.zsh` · Kconfig `Kconfig` · Circom `.circom` |
| Batch 8 (20) | Arduino `.ino` · BitBake `.bb .bbappend` · DeviceTree `.dts .dtsi` · FIDL `.fidl` · IDL `.idl .webidl` · Janet `.janet` · KCL `.kcl` · Linker Script `.ld .lds` · RBS `.rbs` · Slang `.slang` · SourcePawn `.sp` · Squirrel `.nut` · Sproto `.sproto` · SSH Config `ssh_config` · SystemTap `.stp` · Tiger `.tig` · VHS `.tape` · Xresources `.xresources` · Robots.txt `robots.txt` · Desktop Entry `.desktop` |
| Batch 9 (24) | Authzed `.authzed .zed` · Bass `.bass` · BrightScript `.brs` · Cairo `.cairo` · bpftrace `.bt` · Cooklang `.cook` · Corn `.corn` · Faust `.dsp` · FIRRTL `.fir` · GAP `.g .gi` · Gnuplot `.gp .gnu .plt` · goctl `.api` · Godot Resource `.tres .tscn` · Gren `.gren` · Hyprlang `.hypr` · Kos `.kos` · Liquidsoap `.liq` · NQC `.nqc` · Rasi `.rasi` · Requirements `requirements.txt` · Robot Framework `.robot .resource` · TypoScript `.typoscript` · WGSL Bevy `.wgslb` · qmldir `qmldir` |
| Batch 10 (102) | The remainder of the nvim-treesitter registry — Agda, Angular, Apex, Blueprint, Chatito, CPON, DTD, EBNF, Earthfile, Helm, Hoon, Javadoc, Koto, Kusto, LALRPOP, Luau, Markdown Inline, Menhir, Nu, OCamllex, PEM, PO, SOQL, SOSL, Snakemake, SuperCollider, Sway, TableGen, Tact, Teal, Templ, Tera, Terraform, TLA+, TSX, Turtle, Unison, USD, WIT, WXML, YANG, Ziggy, … — see the `LANGS` table at the end of `tools/sync_languages.py` |
| Plain text | everything else |

Extensions are matched in language-table order and **each extension belongs to exactly one language**; the conflicts were resolved deliberately (`.sv/.svh` → SystemVerilog while `.v/.vh` stays Verilog and V uses `.vlang`; `.fs` → F#; `.m` → Objective-C with MATLAB on `.matlab`; `.ino` moved from C++ to Arduino; Blade's real suffix is `.blade.php` but only the last dot is matched and `.php` belongs to PHP, so Blade uses `.blade`). Languages without a unique extension can always be selected manually from the Language menu.

**The Language menu is a two-level A–Z index**, not the category grouping above: top level is "Plain Text" plus every non-empty letter A–Z; each letter holds its languages sorted by name; letters with more than 12 entries are split into even chunks (`S 1-12` / `S 13-24` / `S 25-34`) so no submenu runs off screen. Menu command IDs are `5000 + language-table index`, independent of display order.

![Language menu](screenshot_language_menu.png)

## 7. Adding a Language

Don't edit the six generated files by hand — `tools/sync_languages.py`'s `LANGS` table is the single source of truth:

1. Put the grammar into `third_party/grammars/tree-sitter-<name>/` (`src/parser.c`, optional `src/scanner.c` plus its headers, `queries/highlights.scm`), or fetch in bulk with `python tools/fetch_grammars.py` (it refuses grammars with ABI > 15).
2. Add one row to `LANGS` (grammar name, menu name, extensions, comment tokens, group) and run `python tools/sync_languages.py` — it regenerates `LangDef.cpp`, `menu_language.xml`, `ids.h`, `TsLanguages.cpp`, `CMakeLists.txt` and `gen_ts_queries.py`. **Extensions must not collide with an existing language** (first registration wins).
3. Run `python tools/gen_ts_queries.py` to regenerate the embedded queries in `src/ts/TsQueries.h`.
4. Rebuild (`TS_GRAMMARS` changed, so CMake must re-configure; `build.bat` always does).
5. Verify: build the self-check tool with `tools/build_check_queries.bat`, then run `build\bin\check_queries.exe <name> ...` — it loads the library, checks the ABI, compiles the query and parses `tools/samples/<name>.txt`, reporting the match count. All-OK with matches > 0 means the language is wired up. (A `QUERY_FAIL` only says the *whole-file* `ts_query_new` fails; at runtime the highlighter compiles pattern-by-pattern and drops the bad ones, see §3.5 — verify on a real screenshot when in doubt.)

Hard-won notes from wiring up the 322:

- **Repo ships no generated `parser.c`** (perl, latex): take the ready-made one from the npm package (`tree-sitter-perl`) or the crates.io crate (`tree-sitter-latex`). The `scanner.c` must be the *same version* — check the crate's `.cargo_vcs_info.json` commit; if it was force-pushed away, compare `parser.c`'s `EXTERNAL_TOKEN_COUNT` against the entry count of `scanner.c`'s `enum TokenType` (for latex both are 12).
- **Repo ships no `highlights.scm`** (graphql, typst, just): take it from the nvim-treesitter **`master`** branch, `queries/<lang>/highlights.scm` (the `main` branch is a rewrite and has no queries directory).
- **Cross-directory includes in `scanner.c`** (`#include "../../common/scanner.h"`): put the shared header into `tree-sitter-<name>/common/` and rewrite the include to `../common/scanner.h`. A single shared `grammars/common/` does *not* work — different grammars ship different headers under the same name.
- **Too-old ABIs degrade silently:** the official `tree-sitter-swift` repo's `parser.c` is ABI 10, below the runtime minimum of 13 — the library loads but `ts_parser_set_language` fails and the language shows no colours. The npm package `tree-sitter-swift@0.7.1` carries an ABI 14 build that works.
- **Touch package-copied files:** a `parser.c` copied out of a package keeps its old mtime, and Ninja may decide "unchanged" and only rebuild `scanner.c` — the library then still contains the old ABI. `touch` it after copying.
- **Queries aren't always at `queries/` root:** Crystal's live in `queries/nvim/highlights.scm`.
- **Capture names must be names the role map knows:** Org's bundled query uses Emacs-style `@OrgXxx` captures, none of which map to a style — the file renders all black. Writing a small query with standard captures (`@comment`, `@markup.heading`, `@string`, …) from the grammar's `node-types.json` fixes it.
- **`; inherits: xxx` must be registered by hand:** CUDA's query has only 3 patterns and gets its colours by inheriting C++; add `"cuda": ["cpp"]` to `PARENTS` in `gen_ts_queries.py` (C comes along recursively).
- **Bundled queries can be too weak or out of sync:** Clojure's own query has 6 patterns / 4 matches vs. the nvim version's 47 / 262; Elm's uses Sublime-style captures (`@keyword.control.elm`) that colour nothing here — the nvim version works; Solidity's bundled query doesn't even parse — the nvim version passes all 63 patterns.

## 8. Code Folding (Implemented, Currently Disabled)

**Status: off.** The four fold commands are removed from the View menu, the editor shows no fold margin, and the worker thread no longer computes folds (`CCodeEditorCtrl::kFoldingEnabled = false`).

The reason is not the highlighting logic — it is Scintilla's fold-all on large files: folding an 8 MB / 380 k-line file takes **8.3 s** (`SCI_FOLDALL` contracts fold points one by one, O(n · nesting depth); expanding everything takes 0.13 s). That experience is unacceptable, and folding is a feature the editor can temporarily live without, so it is switched off as a whole.

To bring it back:

1. set `kFoldingEnabled` to `true` in `src/CodeEditorCtrl.h`;
2. re-add the four menu items to `uires/smenu/menu_view.xml` (`1312` Show Fold Margin after `1301`, plus `1313` Toggle Current Block, `1314` Fold All, `1315` Expand All as their own separator-delimited group);
3. rebuild.

The code (`TsFold.cpp`, `ApplyTreeFolds`, the highlighter's fold cache) is all still there. For a permanent re-enable, "Fold All" should be changed to fold only around the visible region, or be issued in batches — the 8-second `SCI_FOLDALL` cannot be routed around.

Implementation notes, for whoever restores it: folding is derived from the syntax tree, not the lexer's `fold` property — a depth-first walk prunes single-line nodes outright; multi-line "container" nodes (`compound_statement`, `class_body`, `statement_block`, `object`, `if_statement`, `match_block`, …) mark their start line as a fold header and raise the level of the lines up to their end line; a fold whose line range is identical to its parent's is not counted twice; a node ending exactly at the next line's start has its end line pulled back one; and `SCI_SETFOLDLEVEL` is sent **only for lines that changed** (resetting the whole cache on every keystroke would re-send 200 k lines — a measured 160 ms/char).

## 9. Known Limitations

- **Very large files are not highlighted:** beyond 32 MB a document degrades to plain text (editing and search still work).
- **Code folding is disabled** — see §8.
- **No embedded-language highlighting:** `<script>` / `<style>` inside HTML, and Vue/Svelte single-file components, get no language injection; only the host grammar colours them.
- **No syntax-tree viewer or bracket-match highlighting yet** — both are natural next steps on top of tree-sitter.
- **Drop-down menus, scrollbars and the find dialog** still use the system light skin (inherited from `soui-sys-resource.dll`), as in CodeEditor.

## 10. Cross-Platform and UI Languages

The port follows the same approach as CodeEditor (completed 2026-11-20):

- **Dependencies:** SOUI4 official master `107ef1e` (2026-11-20) in the project-root `soui4/`; swinx at HEAD `23e62b1` (2026-11-19). (An older `third_party/soui4/` snapshot is kept in the tree but no longer participates in the build.)
- **Adaptations:** `SOUI4_ROOT` points at the root `soui4/`; the hard-coded `WCHAR_SIZE=2` was removed (Linux `wchar_t` is 4-byte UTF-32 — hard-coding it would misalign the string ABI); non-Windows builds get a hand-written UTF-8→UTF-32 `main(argc, argv)` entry (swinx has no `CommandLineToArgvW`); encodings use a POSIX branch with hand-written UTF-8↔UTF-32 conversion and explicit UTF-16 surrogate handling; "open containing folder" uses `xdg-open` off Windows; Segoe MDL2 PUA glyphs are swapped for generic symbols on non-Windows so buttons don't render as `.notdef` boxes; grammar-library suffixes are translated at load time (the registry says `.dll`, Linux loads `ts-*.so`), so the 322-row table stays single-sourced.
- **UI languages:** SOUI's native translator, with `uires/lang/lang_zh.xml` / `lang_en.xml`; the choice persists in `CodeEditor2.ini` and can be switched at runtime. The About dialog is a self-drawn SOUI window on all platforms so it can follow the app's own light/dark theme.
- **Verification status:** Windows — full rebuild and smoke-tested by the author. Linux — a full build with **all 322 grammars** was verified on 2026-12-08 (executable + 322 grammar libraries, 259 MB total, matching the ≈ 260 MB figure above); the three CI workflows cover Linux x86_64/ARM64 and macOS from fresh upstream checkouts. GUI behaviour on non-Windows platforms (font fallback, IME, clipboard) still wants a pass on real hardware.
- **Non-Windows caveats:** `CP_ACP` is treated as UTF-8, so ANSI/GBK semantics don't hold there; `init.xml` names Microsoft YaHei as the UI font, so Linux relies on fontconfig fallback or a bundled font.

## 11. License

This project is released under the [MIT License](LICENSE).

Third-party components keep their own licenses:

- [SOUI4](https://github.com/soui4/soui) — see the SOUI4 repository.
- [Scintilla](https://www.scintilla.org/) — the editing control; the library comes from SOUI4's bundled copy.
- [tree-sitter](https://github.com/tree-sitter/tree-sitter) and its grammar repositories — each grammar keeps its own license (most are MIT).
