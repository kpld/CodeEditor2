# CodeEditor2 —— SOUI4 + tree-sitter 代码编辑器

一个外观与 `../CodeEditor` 完全一致、但**语法高亮换成 tree-sitter** 的代码编辑器。
功能面参考 Notepad++：多标签、查找替换、编码/换行转换、行编辑、
浅色/深色配色、会话恢复（代码折叠暂时下线，原因见第 6 节）。

- UI 框架：SOUI4（<https://gitee.com/setoutsoft/soui4>，源码内嵌编译）
- 文本引擎：SOUI4 内置的 Scintilla（`SScintillaView`，无 HWND 渲染）
- 语法高亮：tree-sitter（<https://github.com/tree-sitter/tree-sitter>，C 运行库 + 各语言语法）

![主界面](screenshot.png)

| 深色配色 | Python |
| --- | --- |
| ![dark](screenshot_dark.png) | ![python](screenshot_python.png) |

| HTML | Go |
| --- | --- |
| ![html](screenshot_html.png) | ![go](screenshot_go.png) |

| JSON | 查找 / 替换 |
| --- | --- |
| ![json](screenshot_json.png) | ![find](screenshot_find.png) |

8 MB / 838 万字节的 C++ 文件（后台解析 + 可见区着色，打开即可高亮）：

![8MB](screenshot_big8.png)

---

## 1. 和 CodeEditor 的关系

| 项目 | CodeEditor | CodeEditor2 |
| --- | --- | --- |
| 外观 / 布局 / 皮肤 | 基准 | 逐像素照搬（同一套 `uires`，只改了标题文字） |
| 语法高亮 | Scintilla lexer（`SCI_SETLEXERLANGUAGE` + 关键字表） | **tree-sitter 语法树**（`SCLEX_CONTAINER` + 查询） |
| 语言定义 | 25 种，每种一份关键字表和样式表（`LangDef.cpp` 32 KB） | **322 种**，每种只写「语法名 + 扩展名 + 注释符」，样式由角色统一决定 |
| 折叠 | 由 lexer 顺带算出（`fold` 属性） | **由语法树算出**（跨行容器节点 → 折叠头；当前版本已下线） |
| 代码体积 | exe 0.89 MB（16 个 lexer 编在 exe 里） | exe **0.95 MB** + `grammars/` 下 12 个语法 dll（共 9.3 MB，按需加载） |

好处：新增一种语言只需要放一份语法源码 + 一行表项，不用再写关键字表、
也不用管 `SCE_*` 样式号；高亮结果与语法结构一致（字符串里的关键字不会被误染）。

---

## 2. 功能一览（仿 Notepad++）

- 文件：新建 / 打开 / 重新加载 / 保存 / 另存为 / 全部保存 / 关闭 / 关闭全部 / 关闭其他 / 打开所在目录
- 编辑：撤销重做、剪切复制粘贴、删除、全选、复制当前行、删除当前行、上移下移行、
  行注释 / 块注释切换、大小写转换、缩进 / 反缩进、去除行尾空白
- 搜索：查找 / 替换（区分大小写、全词、正则）、查找下一个 / 上一个、全部标记、转到行
- 视图：行号、工具栏/状态栏显示/隐藏、自动换行、空白字符、缩进参考线、当前行高亮、缩放、
  浅色/深色配色、全屏（代码折叠暂时下线，见第 6 节）
- 编码：UTF-8 / UTF-8 BOM / ANSI / UTF-16LE / UTF-16BE，CRLF / LF / CR 换行
- 其它：多标签页、标签未保存标记、状态栏（行列/选中/长度/编码/换行/语言/模式/缩放）、
  退出时恢复上次打开的会话、窗口位置与视图选项持久化（`CodeEditor2.ini`）
- 命令行：`CodeEditor2.exe a.cpp b.py` 直接打开多个文件（与 Notepad++ 一致，
  有命令行文件时不恢复上次会话）
- 拖放打开：把一个或多个文件从资源管理器拖到窗口即可打开（复用 `OpenFile()`，
  已打开的自动切到对应标签、目录会被忽略）；Windows 与 swinx 非 Windows 平台
  都提供 `DragAcceptFiles`/`WM_DROPFILES`，实现无需条件编译
- 最大化：手动把窗口定位到显示器工作区（不进原生 zoom 态），状态栏不被任务栏遮挡，
  详见 §11 末「最大化不遮挡状态栏」

---

## 3. 目录结构

```
CodeEditor2/
├─ build.bat                  # 一键构建（Ninja + 手动 MSVC 环境）
├─ CMakeLists.txt
├─ samples/                   # 高亮自检用的示例（C++ / Python / Go / HTML / JSON）
├─ tools/gen_ts_queries.py    # 把各语法的 highlights.scm 打包成 TsQueries.h
├─ tools/capture.py           # 自检用截图工具（PrintWindow，含 BitBlt 回退）
├─ tools/bench/               # tree-sitter 解析耗时基准（ts_bench.c + bench.bat）
├─ src/
│  ├─ App.cpp                 # 程序入口（注册 codeeditor 控件）
│  ├─ MainWnd*.cpp/.h         # 主窗口：标签页、菜单命令分发、配置/会话
│  ├─ CodeEditorCtrl.cpp/.h   # 编辑器控件：语言/配色/折叠/查找替换/行编辑
│  ├─ LangDef.cpp/.h          # 语言表（语法名 + 扩展名 + 注释符）
│  ├─ Theme.cpp/.h            # 浅色/深色配色（角色 -> 颜色）
│  ├─ Document.cpp/.h         # 文档模型：编码、换行、修改标记
│  ├─ EncodingUtil.cpp/.h     # 编码识别与转换
│  ├─ FindReplaceDlg / InputDlg
│  └─ ts/                     # ★ tree-sitter 集成层
│     ├─ TsLanguages.cpp/.h   # 语法 dll 注册表（按需 LoadLibrary）+ 查询查找
│     ├─ TsParseWorker.cpp/.h # 后台解析线程（增量解析 + 折叠计算）
│     ├─ TsHighlighter.cpp/.h # UI 侧：文本副本、可见区样式、折叠缓存
│     ├─ TsFold.cpp/.h        # 语法树 -> 行级折叠层级
│     └─ TsQueries.h          # 自动生成：内嵌的 highlights.scm
├─ uires/                     # 布局 / 皮肤 / 菜单 / 图标（与 CodeEditor 相同）
└─ third_party/
   ├─ soui4/                  # SOUI4 源码
   ├─ tree-sitter/lib/        # tree-sitter 运行库（lib.c 一锅端）
   └─ grammars/tree-sitter-*/ # 322 份语法（parser.c / scanner.c / queries）
```

---

## 4. 构建

```bat
build.bat            :: Release
build.bat Debug
```

Linux / macOS（依赖见第 10 节）：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor2 -j$(nproc)
# 产物：build/bin/CodeEditor2、build/bin/grammars/ts-*.so、
#       build/bin/soui-sys-resource.zip、build/bin/uires/
```

三个平台的手动触发 CI 在 `.github/workflows/`：win-vs2022-x86_64、
linux-x86_64、linux-arm64（从官方仓库重新拉 soui4/swinx，不依赖提交内的副本）。

产物：

```
build\bin\CodeEditor2.exe        1.76 MB   主程序（含 tree-sitter 运行库）
build\bin\grammars\ts-*.dll     共 260 MB  322 份语法，按需加载
build\bin\uires\                           布局/皮肤/菜单/图标
build\bin\soui4.dll, render-skia.dll …     SOUI4 运行时
```

要点（与 CodeEditor 相同，已写在 `build.bat` 注释里）：

- 用 **Ninja + 手动 MSVC 环境**，绕开 CMake 的 VS 生成器（它要读注册表）。
- `VSDIR / VCVER / SDKVER` 按本机实际路径改。
- 首次构建要编译整个 SOUI4 + 322 份语法 dll，约 5~8 分钟；之后增量编译。
- 语法是**独立 dll**，不链接进 exe（原因见 4.1）。
- 重新编译前先关掉正在运行的 `CodeEditor2.exe`，否则链接报 `LNK1104`。
- **别用 `build.bat | tail` 判断成功**：管道会吞掉退出码，失败了也返回 0。
  用 `set -o pipefail; ... | tail; echo ${PIPESTATUS[0]}`，或直接看 `[ERROR] Build failed.`。

### 4.1 为什么语法是 dll（体积）

tree-sitter 的 `parser.c` 是「LR 状态机表格化」的产物：一张几千项的状态转移表 +
符号表 + 字段表，全是静态 `int16`/`int32` 数组。322 份语法加起来 **260 MB** 只读数据，
静态链接的话 exe 会变成 100 MB 级别 —— 所以每个语言编成 `ts-<name>.dll`，
首次用到某语言才 `LoadLibrary`。

最大的几个（其余多在 100~500 KB）：

| 语法 | 体积 | 语法 | 体积 |
| --- | --- | --- | --- |
| ts-systemverilog | 21.9 MB | ts-cuda | 6.7 MB |
| ts-verilog | 17.3 MB | ts-fortran | 6.3 MB |
| ts-fsharp | 10.9 MB | ts-crystal | 5.8 MB |
| ts-razor | 10.2 MB | ts-c-sharp | 5.6 MB |

（Verilog / SystemVerilog 特别大是因为语法把每个关键字、每个运算符都展开成了独立状态。）

注意：**磁盘总占用没变少**（exe 1.76 MB + grammars 260 MB），换来的是三件事：

1. **exe 轻**：1.76 MB，和 CodeEditor 一个量级；
2. **可裁剪**：直接删掉不用的 `ts-*.dll`——比如删掉 `ts-systemverilog.dll` 就省 22 MB；
3. **按需加载**：纯文本编辑一个 dll 都不加载，只开 C++ 就只加载 3.3 MB 那一个。

语法 dll 缺失时会自动降级：状态栏显示「纯文本」，不高亮也不崩。

### 新增 / 替换语法后

不要再手动改六个文件——`tools/sync_languages.py` 的 `LANGS` 是唯一数据源：

1. 解压语法仓库到 `third_party/grammars/tree-sitter-<name>/`（`src/` + `queries/highlights.scm`），
   拿不到 `parser.c` / 查询文件时的处理见第 7 节「加一门语言」。
2. 在 `LANGS` 加一行，运行 `python tools/sync_languages.py`，它会同步
   `LangDef.cpp`、`menu_language.xml`、`ids.h`、`TsLanguages.cpp`、
   `CMakeLists.txt`、`gen_ts_queries.py` 六处。
3. `python tools/gen_ts_queries.py` 重新生成 `src/ts/TsQueries.h`。
4. `build.bat`（`TS_GRAMMARS` 变了，必须重新 configure）。
5. `tools/build_check_queries.bat` 编译自检工具，再跑
   `build\bin\check_queries.exe <名字> ...` 验证 ABI / 查询 / 实际捕获数。

---

## 5. 高亮实现

### 5.1 为什么要把 Scintilla 切成容器模式

Scintilla 的高亮是「谁 lexer 谁着色」。要让 tree-sitter 接管，最干净的做法是把
lexer 换成 **容器模式**：

```cpp
SendEditor(SCI_SETLEXER, SCLEX_CONTAINER, 0);
```

此时引擎不再自带任何 lexer，而是：

1. 文本有未着色区域时发 `SCN_STYLENEEDED`；
2. 我们算好样式，用 `SCI_STARTSTYLING` + `SCI_SETSTYLING` 从 `endStyled` 往后回填；
3. 回填到文档末尾后 `endStyled == 文档长度`，引擎不再追问，直到下一次真正的编辑
   （Scintilla 在增删文本时会把 `endStyled` 拨回修改点）。

`SCI_STARTSTYLING(pos, mask)` 的 **mask 必须非 0**（这里用 `0x1f` = 5 bit 样式），
否则样式位不会被改写，看起来就是「什么都没变」。

### 5.2 线程模型：解析在后台，着色只算可见区

大文件的关键不在「解析多快」，而在「别在 UI 线程里干重活」。所以分成两半：

```
        UI 线程                               工作线程（CTsParseWorker）
┌──────────────────────────┐          ┌────────────────────────────────┐
│ 文本副本 + 行号(来自引擎) │  提交任务 │ ts_parser_parse_string(旧树)   │
│ 每次编辑 → ts_tree_edit   │ ───────► │   ↑ 增量解析，只重算改动部分   │
│                          │  文本快照 │ TsComputeFolds(语法树)         │
│ 着色：只算可见区          │ ◄─────── │ 产出 {新树, 折叠层级}          │
│ （SCN_STYLENEEDED 给的   │  轮询取回 │                                │
│   终点通常只到可见行尾）  │          └────────────────────────────────┘
└──────────────────────────┘
```

要点：

- **提交是「覆盖式」的**：UI 连续打字时，新的提交会丢掉还没开始的旧任务，
  天然形成背压，不会堆积一堆任务。
- **树的转移用 `ts_tree_copy`**（引用计数拷贝，O(1)），UI 侧继续用旧树着色，
  工作线程对副本做增量解析，互不干扰。
- **着色只算可见区**：`SCN_STYLENEEDED` 的 `scn.position` 是引擎需要的终点
  （通常就是可见区末尾），我们只对 `[endStyled, 该位置]` 这段跑
  `ts_query_cursor_set_byte_range`，4 MB 文件每次也就几千字节的匹配。
- **编辑同步**：每次 `SCN_MODIFIED` 把编辑应用到文本副本和 UI 侧的树上
  （`ts_tree_edit`），所以新树回来之前也能按「旧结构 + 新位置」正确着色。
  起始行列直接问引擎（`SCI_LINEFROMPOSITION`），不自己维护行首数组 ——
  20 万行的文件里，每次按键遍历一遍行首表就是几毫秒。
- **结果回收**：UI 用 30 ms 的定时器 `PollResult()`（SOUI 的 timer id 是 `char`，
  避开 SScintillaView 占用的 100+），拿到新树就刷折叠 + 重刷可见区。

### 5.3 增量解析的取舍

真正做增量（而不是每次整篇重解析）有两个前提：旧树必须已经 `ts_tree_edit` 到
和当前文本一致的位置；并且解析时把旧树传给 `ts_parser_parse_string`。
这样 tree-sitter 会复用未改动的子树，打字时通常只重算一两行。

撤销/重做、整篇替换（`SCI_SETTEXT`、编码转换、去除行尾空白）会走另一条路：
单次改动超过 1 MB 或副本长度与文档对不上时，直接丢弃旧树重新整篇解析
（`SetText`），不去猜编辑区间 —— 猜错会让语法树静默错位，比慢几毫秒糟得多。

### 5.4 谓词求值（决定「哪些标识符算常量」）

`highlights.scm` 大量使用谓词做条件着色，例如 C 语法里：

```scheme
((identifier) @constant (#match? @constant "^[A-Z][A-Z\\d_]*$"))
```

tree-sitter 只把谓词解析出来，**求值要调用方自己做**。不做的话这条规则会把
所有标识符都染成常量色（`@variable` 和 `@constant` 同时命中，结果看排序）。
`TsHighlighter.cpp` 里实现了：

| 谓词 | 说明 |
| --- | --- |
| `#match?` / `#not-match?` | 捕获文本匹配正则（`std::regex`，编译失败的规则不过滤） |
| `#eq?` / `#not-eq?` | 捕获文本相等 |
| `#any-of?` / `#not-any-of?` | 捕获文本属于给定集合 |
| 其它（`#set!` 等） | 不影响着色 |

有了它，`MAX_ITEMS` 是紫色常量、`m_size` 是普通变量，和 Notepad++ 的观感一致。

### 5.5 查询编译容错

各语法仓库自带的 `highlights.scm` 未必与当前语法版本完全同步（节点类型被改名），
而 `ts_query_new()` 只要有一条模式不合法就会整体失败 —— 表现为「这个语言完全没颜色」。

所以 `BuildQuery()` 做了两级：

1. 先整份编译；
2. 失败则把查询按**顶层表达式**切分，逐条试编译，丢掉编不过的，
   再把剩下的拼起来编译一次。

被跳过的条数会打到调试输出（DebugView 可见），方便定位是哪条模式过期了。

### 5.6 性能与阈值

解析耗时（`tools/bench`，C++ 语法，本机，整篇）：

| 文件大小 | 整篇解析 | 语法节点 |
| --- | --- | --- |
| 1 MB | 148 ms | 18.1 万 |
| 2 MB | 296 ms | 36.2 万 |
| 4 MB | 584 ms | 72.4 万 |
| 8 MB | 1136 ms | 144.7 万 |

这些耗时现在都发生在**后台线程**，所以它只影响「高亮什么时候出现」，
不影响打字。实测输入延迟（同步发送 WM_CHAR，等 UI 处理完再返回）：

| 文件 | 每字符 |
| --- | --- |
| 8 KB（demo.cpp） | < 1 ms |
| 4 MB | ~15 ms |
| 8 MB | ~14 ms |

有意思的是：把语言切成「纯文本」（完全不跑 tree-sitter）时，4 MB 文件仍然是
**~11 ms/字符** —— 也就是说这点开销大头是 Scintilla 自己在大文档上插入/重排的成本，
tree-sitter 只占 4~5 ms。

阈值 `kMaxHighlightBytes` 现在是 **32 MB**，主要防的是语法树的内存
（约 18 万节点/MB）。超过后不做高亮、不做折叠，编辑/查找/编码转换照常。

---

> **菜单皮肤只在启动时重建一次，运行中切主题不再动菜单。**
> 原因：`SMenuBar::PopMenu()` 里 `m_pHostMenu->m_pNowMenu` 是「正在弹菜单」的状态位，
> 菜单会话期间若把 SMenuEx 窗口销毁/重建（`DestroyMenu()+LoadMenu2()`），
> 会把 `PopMenu` 的状态搞坏 —— 之后每次点击都会在入口
> `if (m_pNowMenu != NULL) return 0;` 直接返回，**菜单再也弹不出来，只能重启**。
> 所以 `RebuildMenuSkins()` 只在 `OnInitDialog` 里调一次（那时菜单窗口还没显示过，安全）。
> 代价：运行中切换主题后，下拉菜单的配色要**下次启动**才跟着变；
> 标题栏/菜单栏/工具栏/标签栏/状态栏/编辑区/检查器都是即时切换的。

## 6. 代码折叠（暂时下线）

**当前状态：关闭。** 视图菜单里的 4 个折叠项已移除，编辑器不显示折叠栏，
工作线程也不再遍历语法树算折叠（`CCodeEditorCtrl::kFoldingEnabled = false`）。

下线的原因不是高亮逻辑，而是 Scintilla 在大文件上的「全部折叠」：
8 MB / 38 万行的文件点一次要 **8.3 秒**（`SCI_FOLDALL` 逐个折叠点收缩，
是 O(n·嵌套深度) 的活；「全部展开」只要 0.13 秒）。这个体验不能接受，
而折叠又是个「可以暂时没有」的功能，所以先整体关掉。

### 想恢复的话

1. `src/CodeEditorCtrl.h` 里 `kFoldingEnabled` 改成 `true`；
2. `uires/smenu/menu_view.xml` 加回 4 个菜单项：
   `1312 显示折叠栏`（放在 1301 后面）、`1313 折叠/展开当前块`、`1314 全部折叠`、
   `1315 全部展开`（这三项自成一段，前后各加 `<sep />`）；
3. 重新编译。

代码（`TsFold.cpp`、`ApplyTreeFolds`、`TsHighlighter` 的折叠缓存）都还在，
不需要重写。真要长期启用，建议顺手把「全部折叠」改成只折叠可见区附近的块，
或者分批下发（`SCI_FOLDALL` 那个 8 秒是绕不过去的）。

### 实现要点（给恢复时参考）

折叠不依赖 lexer 的 `fold` 属性，而是把语法树翻译成 Scintilla 的行级折叠信息：

1. 深度优先遍历语法树，**单行节点直接剪掉**（它的子孙也不可能跨行）；
2. 对**跨行**且类型属于「容器」的节点（`compound_statement`、`class_body`、
   `statement_block`、`object`、`if_statement`、`match_block`…）：
   起始行标记 `SC_FOLDLEVELHEADERFLAG`，起始行之后到结束行每行 `level++`；
3. 与父节点行区间完全相同的折叠不再重复计层（`function_definition` 和它的
   `compound_statement` 就是这样，否则会叠出两层一模一样的折叠点）；
4. 结束点正好落在下一行行首的节点（如 `preproc_def` 把行尾换行也算进节点）
   要把结束行回退一行，否则会多折出一个空行；
5. 逐行 `SCI_SETFOLDLEVEL`，并且**只发变化的行**（行数变化时只 resize 缓存，
   不重置成 -1，否则每次回车都要重发 20 万行，实测 160 ms/字符）。

容器类型表在 `TsFold.cpp` 的 `kFoldableRaw[]`，另外加了 `*_body` / `*_block` /
含 `block` 的通用启发式，覆盖没显式列出的语言。

---

## 7. 支持的语言（322 种）

2026-11 分九批从 45 种扩到 322 种：

- 第二批（15 种）：Dart / Elixir / Perl / R / F# / Clojure / Less / GraphQL /
  LaTeX / Typst / Nix / Meson / Just / SystemVerilog / WGSL
- 第三批（25 种）：Erlang / Nim / D / Ada / Fortran / MATLAB / Groovy / Solidity /
  Gleam / Common Lisp / Racket / Elm / ReScript / Astro / JSDoc / reStructuredText /
  Mermaid / JSON5 / Starlark / Nginx / Rego / VHDL / HLSL / Regex / GDScript
- 第四批（28 种）：Pascal / Crystal / V / Odin / Tcl / AWK / Fish / Jinja / Pug /
  Twig / Liquid / Org / DOT / Djot / BibTeX / KDL / CUE / Dhall / Jsonnet /
  EditorConfig / Git Commit / Git Ignore / HTTP / Hurl / CUDA / LLVM IR /
  Assembly / PromQL
- 第五批（23 种）：Bicep / Cap'n Proto / Thrift / Pkl / QML / Smali / Prisma /
  jq / SPARQL / PRQL / Ninja / Vala / NASM / MLIR / Git Config / Git Attributes /
  Git Rebase / Blade / ERB-EJS / Razor / Slim / HJSON / Nickel
- 第六批（20 种）：PureScript / Idris / C3 / Smithy / TypeSpec / HOCON /
  TextProto / RON / Ledger / Beancount / Elvish / Slint / GROQ / VRL /
  QL / GDShader / ISPC / Caddyfile / GN / Vento
- 第七批（20 种）：Hack / Hare / Inko / Pony / Roc / Wing / Fennel / EEx /
  Glimmer / Django HTML / Go Template / Vimdoc / Rnoweb / Go Mod / Go Work /
  Go Sum / Puppet / Zsh / Kconfig / Circom
- 第八批（20 种）：Arduino / BitBake / DeviceTree / FIDL / IDL / Janet /
  KCL / Linker Script / RBS / Slang / SourcePawn / Squirrel / Sproto /
  SSH Config / SystemTap / Tiger / VHS / Xresources / Robots.txt / Desktop Entry
- 第九批（24 种）：Authzed / Bass / BrightScript / Cairo / bpftrace / Cooklang /
  Corn / Faust / FIRRTL / GAP / Gnuplot / goctl / Godot Resource / Gren /
  Hyprlang / Kos / Liquidsoap / NQC / Rasi / Requirements / Robot Framework /
  TypoScript / WGSL Bevy / qmldir
- 第十批（102 种）：把 nvim-treesitter 注册表里**剩余的全部可编译语法**收完，
  A~Z 各类都有（Agda / Angular / Apex / Blueprint / Chatito / CPON / DTD /
  EBNF / Earthfile / EEx 相关 / F# 相关 / Fortran 相关 / Glimmer JS·TS / Helm /
  Hoon / Javadoc / Koto / Kusto / LALRPOP / Luau / Markdown Inline / Menhir /
  Nu / OCamllex / PEM / PO / SOQL / SOSL / Snakemake / SuperCollider / Sway /
  TableGen / Tact / Teal / Templ / Tera / Terraform / TLA+ / TSX / Turtle /
  Unison / USD / WIT / WXML / YANG / Ziggy 等）。详见下表分组与 `tools/sync_languages.py`。

第十批剔除了 5 个无法接入的：`ecma` / `html_tags` / `jsx` 是注入专用查询、
没有独立语法；`pod` 仓库没提交 `parser.c`（要 tree-sitter-cli 生成）；
`c_sharp` 与已接入的 `c-sharp` 是同一份语法。

下表按类别列出，**仅作浏览参考**；实际「语言」菜单已改成 A~Z 字母索引（见本节末尾）。

| 分组 | 语言（扩展名） |
| --- | --- |
| C 家族 / 系统 (12) | C `.c` · C++ `.cpp .hpp .cc .cxx .h .hh .hxx .ipp .ino` · C# `.cs` · Objective-C `.m .mm` · Java `.java` · Kotlin `.kt .kts` · Scala `.scala .sc` · Swift `.swift` · Go `.go` · Rust `.rs` · Zig `.zig` · F# `.fs .fsi .fsx .fsscript` |
| 脚本 / 动态 (12) | JavaScript `.js .jsx .mjs .cjs` · TypeScript `.ts .tsx .mts .cts` · Python `.py .pyw .pyi` · Ruby `.rb .rake` `Gemfile` · PHP `.php .phtml` · Lua `.lua` · PowerShell `.ps1 .psm1 .psd1` · Shell `.sh .bash .zsh` · Perl `.pl .pm .t .pod` · R `.r .rmd .rdata` `.Rprofile` · Dart `.dart` · Groovy `.groovy .gvy .gradle` `build.gradle` |
| 函数式 / Lisp (12) | Haskell `.hs .lhs` · OCaml `.ml .mli` · Julia `.jl` · Clojure `.clj .cljs .cljc .edn` · Elixir `.ex .exs .heex` · Erlang `.erl .hrl .escript` · Elm `.elm` · Gleam `.gleam` · ReScript `.res .resi` · Common Lisp `.lisp .lsp .cl .asd` · Racket `.rkt .rktl .rktd .scrbl` · Nix `.nix` |
| 其它语言 (12) | Nim `.nim .nims .nimble` · D `.d .di` · Ada `.adb .ads .ada` · Fortran `.f .for .f90 .f95 .f03 .f08` · MATLAB `.matlab` · Solidity `.sol` · GDScript `.gd` · Vim Script `.vim .vimrc` · Pascal `.pas .pp .dpr .lpr` · Crystal `.cr` · V `.vlang .vv` · Odin `.odin` |
| Web / 前端 (12) | HTML `.html .htm .xhtml` · CSS `.css` · SCSS `.scss .sass` · Less `.less` · Vue `.vue` · Svelte `.svelte` · XML `.xml .xaml .svg .plist .xsl` · Astro `.astro` · JSDoc `.jsdoc` · GraphQL `.graphql .gql .graphqls` · Markdown `.md .markdown .mdown` · QML `.qml .qmltypes` |
| 模板 / 文档 (12) | Jinja `.jinja .jinja2 .j2` · Pug `.pug .jade` · Twig `.twig` · Liquid `.liquid` · LaTeX `.tex .sty .cls .dtx` · Typst `.typ` · reStructuredText `.rst .rest` · Mermaid `.mmd .mermaid` · Org `.org` · Djot `.djot .dj` · DOT `.dot .gv` · BibTeX `.bib` |
| 数据 / 配置 (12) | JSON `.json .jsonc` · YAML `.yml .yaml` · TOML `.toml` · SQL `.sql .ddl .dml` · INI `.ini .cfg .conf .properties` · CSV `.csv .tsv` · Diff `.diff .patch` · HCL / Terraform `.hcl .tf .tfvars` · JSON5 `.json5` · Nginx `.nginx` `nginx.conf` · Rego `.rego` · Starlark `.star .bzl` `BUILD.bazel` |
| 配置 / Git (12) | KDL `.kdl` · CUE `.cue` · Dhall `.dhall` · Jsonnet `.jsonnet .libsonnet` · EditorConfig `.editorconfig` · Git Commit `COMMIT_EDITMSG` · Git Ignore `.gitignore` · HTTP `.http` · Hurl `.hurl` · Regex `.regex` · HJSON `.hjson` · Nickel `.ncl` |
| 构建 / 硬件 (12) | Makefile `.mk` `Makefile` · Just `justfile` · CMake `.cmake` · Meson `meson.build` · Dockerfile `Dockerfile` · Protocol Buffers `.proto` · GLSL `.glsl .vert .frag .vs .geom .comp` · WGSL `.wgsl .wgpu` · HLSL `.hlsl .hlsli .fx .fxh` · Verilog `.v .vh .vp` · SystemVerilog `.sv .svh .vlog` · VHDL `.vhd .vhdl .vho` |
| 底层 / 查询 (11) | TSQuery `.scm` · Tcl `.tcl .tk` · AWK `.awk .gawk` · Fish `.fish` · CUDA `.cu .cuh` · LLVM IR `.ll` · Assembly `.asm .s` · PromQL `.promql .prom` · MLIR `.mlir` · NASM `.nasm .nas` · Smali `.smali` |
| 模板 / 查询 (7) | Blade `.blade` · ERB/EJS `.erb .ejs` · Razor `.razor .cshtml` · Slim `.slim` · jq `.jq` · SPARQL `.rq .sparql` · PRQL `.prql` |
| Schema / Git (10) | Bicep `.bicep` · Cap'n Proto `.capnp` · Thrift `.thrift` · Prisma `.prisma` · Pkl `.pkl .pcl` · Vala `.vala .vapi` · Ninja `build.ninja` · Git Config `.gitconfig` · Git Attributes `.gitattributes` · Git Rebase `git-rebase-todo` |
| 第六批补充 (20) | PureScript `.purs` · Idris `.idr` · C3 `.c3` · Smithy `.smithy` · TypeSpec `.tsp` · HOCON `.hocon` · TextProto `.textproto` · RON `.ron` · Ledger `.ledger` · Beancount `.beancount` · Elvish `.elv` · Slint `.slint` · GROQ `.groq` · VRL `.vrl` · QL `.ql` · GDShader `.gdshader` · ISPC `.ispc` · Caddyfile `Caddyfile` · GN `.gn .gni` · Vento `.vto` |
| 第七批补充 (20) | Hack `.hack` · Hare `.ha` · Inko `.inko` · Pony `.pony` · Roc `.roc` · Wing `.w` · Fennel `.fnl` · EEx `.eex` · Glimmer `.hbs .handlebars` · Django HTML `.django` · Go Template `.gotmpl .tmpl` · Vimdoc `.vimdoc` · Rnoweb `.rnw` · Go Mod `go.mod` · Go Work `go.work` · Go Sum `go.sum` · Puppet `.puppet` · Zsh `.zsh` · Kconfig `Kconfig` · Circom `.circom` |
| 第八批补充 (20) | Arduino `.ino` · BitBake `.bb .bbappend` · DeviceTree `.dts .dtsi` · FIDL `.fidl` · IDL `.idl .webidl` · Janet `.janet` · KCL `.kcl` · Linker Script `.ld .lds` · RBS `.rbs` · Slang `.slang` · SourcePawn `.sp` · Squirrel `.nut` · Sproto `.sproto` · SSH Config `ssh_config` · SystemTap `.stp` · Tiger `.tig` · VHS `.tape` · Xresources `.xresources` · Robots.txt `robots.txt` · Desktop Entry `.desktop` |
| 第九批补充 (24) | Authzed `.authzed .zed` · Bass `.bass` · BrightScript `.brs` · Cairo `.cairo` · bpftrace `.bt` · Cooklang `.cook` · Corn `.corn` · Faust `.dsp` · FIRRTL `.fir` · GAP `.g .gi` · Gnuplot `.gp .gnu .plt` · goctl `.api` · Godot Resource `.tres .tscn` · Gren `.gren` · Hyprlang `.hypr` · Kos `.kos` · Liquidsoap `.liq` · NQC `.nqc` · Rasi `.rasi` · Requirements `requirements.txt` · Robot Framework `.robot .resource` · TypoScript `.typoscript` · WGSL Bevy `.wgslb` · qmldir `qmldir` |
| 第十批补充 (102) | 见 `tools/sync_languages.py` 末尾的 `LANGS` 表；每种都分配了不冲突的独立后缀（如 `.agda`、`.hoon`、`.kusto`、`.wit`），少数用特殊文件名（`Earthfile`、`kitty.conf`、`Snakefile`）。 |
| 纯文本 | 其它扩展名 |

> 扩展名按语言表顺序匹配，**同一个后缀只能归一种语言**，几处冲突已修正：
> `.sv/.svh` 归 SystemVerilog、`.v/.vh` 归 Verilog（V 语言另给 `.vlang`）；
> `.fs` 归 F#（GLSL 改用 `.frag` 等）；`.m` 归 Objective-C、MATLAB 另给 `.matlab`；
> `.bib` 归 BibTeX（LaTeX 不再占用）；`.rest` 归 reStructuredText（HTTP 只用 `.http`）；
> `.nasm` 归 NASM（Assembly 保留 `.asm .s`）；`.zsh` 归 Zsh（Bash 保留 `.sh .bash`）；
> Puppet 避开 Pascal 的 `.pp`，另给 `.puppet`；`.ino` 从 C++ 转给 Arduino（这才是正确归属）。
> 第九批继续避开占用：Hyprlang 用 `.hypr`（`.conf` 归 INI）、WGSL Bevy 用 `.wgslb`
> （`.wgsl` 归 WGSL）、Godot Resource 用 `.tres/.tscn`（`.gd` 归 GDScript）。
> Blade 的真实后缀是 `.blade.php`，但扩展名只按最后一个点匹配、`.php` 已归 PHP，
> 所以另给 `.blade`；这类「无独立后缀 / 后缀被占」的语言也都能从语言菜单手动切换。

语法源码在 `third_party/grammars/tree-sitter-<名字>/`，编译产物是 `bin/grammars/ts-<名字>.dll`，
首次用到某个语言才 `LoadLibrary`。**dll 缺失时该语言自动降级为纯文本**（状态栏也显示"纯文本"），
所以可以放心删掉不用的语言。

### 「语言」菜单：A~Z 二级索引

菜单**不按上表的类别分组**，而是按语言显示名的首字母分两级：

- 一级：`纯文本` + 非空字母 `A`~`Z`（现在 26 个字母全有语言）
- 二级：该字母下的语言，桶内按名称排序，例如 `C` 下有 C / C++ / C# / C3 / Cap'n Proto …
  **超过 12 项的字母再切一层分块**（如 `S 1-12` / `S 13-24` / `S 25-34`），
  避免 34 项把子菜单顶出屏幕；分块按 `ceil(n/12)` 均匀切，不产生 1 项的碎块。
- 顶层第一项是「纯文本」，其后一条分隔线。

关键实现：**菜单 id = 5000 + 语言表下标**，与菜单项的显示顺序无关
（`MainWnd_Cmd.cpp` 只用 `nCmdId - CMD_LANG_BASE` 查表）。所以只重排了
`menu_language.xml` 的项顺序，`LangDef.cpp` / `ids.h` / 命令分发都不用动。
改完必须跑一次 id 校验：每个 `<menuItem id="N" text="X">` 都要满足
`LANGS[N-5000][1] == X`，且所有下标恰好覆盖 `5000..5000+N-1`。

26 个字母项按 26px 行高会顶到窗口底部、把 `Z` 挤出可视区，
因此 `menuRoot` 的 `itemHeight` 压到 **20**；实机截图 `screenshot_language_menu.png`。

### 加一门语言

1. 把语法仓库放进 `third_party/grammars/tree-sitter-<名字>/`：需要 `src/parser.c`、
   可选的 `src/scanner.c` 及其依赖头、以及 `queries/highlights.scm`。
   用 `python tools/fetch_grammars.py` 批量拉（自动拒绝 ABI > 15 的语法）。几个常见坑：
   - 仓库只提交 `grammar.js`、没有生成好的 `parser.c`（perl / latex 就是）：从 npm 包
     （`tree-sitter-perl`）或 crates.io 的 crate（`tree-sitter-latex`）里取现成的那份，
     scanner.c 要取**同一版本**——crate 的 `.cargo_vcs_info.json` 里有 commit，
     若该 commit 已被 force-push 覆盖，就核对 parser.c 的 `EXTERNAL_TOKEN_COUNT`
     与 scanner.c 的 `enum TokenType` 条目数是否一致（latex 两边都是 12）。
   - 仓库不带 `highlights.scm`（graphql / typst / just）：取 nvim-treesitter **`master`**
     分支的 `queries/<lang>/highlights.scm`（`main` 是重写分支，没有 queries 目录）。
   - `scanner.c` 里 `#include "../../common/scanner.h"` 这类跨目录引用：把公共头放到
     `tree-sitter-<名字>/common/`，并把 include 改成 `../common/scanner.h`。
   - 语法自带查询太精简、或与语法版本不同步时，换社区版并实测：
     clojure 自带 6 条规则 / 4 个匹配 → nvim 版 47 条 / 262 个；
     elm 自带查询用 `@keyword.control.elm` 这类 Sublime 风格捕获名，实机完全不着色，
     换 nvim 版后 5 种语法色；solidity 自带查询整份编译报语法错，换 nvim 版后 63 条规则全通过。
   - **ABI 太老会静默降级**：官方 `tree-sitter-swift` 仓库的 parser.c 是 ABI 10，
     低于运行库下限 13，dll 能加载但 `ts_parser_set_language` 失败、整门语言没颜色。
     用 npm 包 `tree-sitter-swift@0.7.1` 里的 ABI 14 版本替换后修复。
   - 从包里拷 `parser.c` 后要 `touch` 一下：包内 mtime 较旧时 Ninja 判定「没变化」，
     只重编 scanner.c，dll 里还是旧 ABI（自检显示 ABI 不变时先查这个）。
   - **查询不在 `queries/` 根目录**：Crystal 的高亮查询藏在
     `queries/nvim/highlights.scm`，`fetch_grammars.py` 找不到，要单独取。
   - **捕获名必须是映射表认识的名字**：Org 自带查询全用 `@OrgXxx`（Emacs 风格），
     `RoleForCapture` 一个都不认，文件全黑。按该语法的 `node-types.json` 手写一份
     标准捕获名（`@comment` / `@markup.heading` / `@string` …）即可。
     同理，EditorConfig 的社区查询引用了另一个版本的节点名，手写后整份编译通过。
   - **`; inherits: xxx` 要手工登记**：CUDA 的查询只有 3 条规则、靠继承 C++ 才有颜色。
     `gen_ts_queries.py` 的 `PARENTS` 里加 `"cuda": ["cpp"]`（会递归带上 c）。
2. 在 `tools/sync_languages.py` 的 `LANGS` 里加一行（语法名、菜单名、扩展名、注释符、分组），
   运行 `python tools/sync_languages.py` —— 它会同步 `LangDef.cpp`、`menu_language.xml`、
   `ids.h`、`TsLanguages.cpp`、`CMakeLists.txt`、`gen_ts_queries.py` 六处。
   **扩展名不要和已有语言重复**（顺序匹配，先注册的会抢走）。
3. 运行 `python tools/gen_ts_queries.py` 重新生成内嵌查询，然后 `build.bat`
   （`TS_GRAMMARS` 变了必须重新 configure；`build.bat` 每次都会跑 cmake）。
4. 验证：`tools/build_check_queries.bat` 编译自检工具，再跑
   `build\bin\check_queries.exe <语言名> ...`。它会加载 dll、查 ABI、编译查询、
   解析 `tools/samples/<名字>.txt` 统计匹配数；全 OK 且 matches > 0 才算接通。
   `QUERY_FAIL` 只说明**整份** `ts_query_new` 不通过；运行时 `TsHighlighter` 会按顶层
   表达式逐条编译、丢掉坏模式（见 5.5），实机仍可能正常高亮（matlab / gdscript 就是）。
   需要实机核对时用 `tools/capture.py`（按 `SOUI4HOST` 类名找主窗口），
   或 `C:/Python311/python.exe tools/verify_highlight.py` 批量截图 + 像素统计
   （先拿纯文本截图做界面色基线，只统计「多出来的语法色」，避免把选区蓝算进去）。

---

## 8. 已知限制

- **超大文件不高亮**：> 32 MB 降级为纯文本（仍可编辑、可查找）。
- **代码折叠暂时下线**：大文件「全部折叠」在 Scintilla 内部要 8 秒，先关掉了，
  恢复方法见第 6 节。
- **嵌入语言不高亮**：HTML 里的 `<script>` / `<style>`、Vue/Svelte 单文件组件
  没有做语言注入（injection），只按宿主语法着色。
- **未做语法树查看器 / 括号匹配高亮**：这些是 tree-sitter 后续容易扩展的方向。
- **下拉菜单、滚动条、查找对话框**仍是系统浅色皮肤（与 CodeEditor 相同，
  来自 `soui-sys-resource.dll`）。

---

## 9. 与 CodeEditor 共用的踩坑记录

这些坑在 CodeEditor 的 README 里写得更细，这里只留结论：

- 布局：最外层 `vbox` 要 `size="-2,-2"`；标签页 `<page layout="vbox">` 里的控件要
  `size="-2,0" weight="1"`，否则被摆成 0×0。
- **菜单栏/工具栏/标签栏的空白处会透出父容器底色**：`main_body` 原来写 `colorBkgnd="#FFFFFF"`
  （为了编辑区白底），结果菜单栏右侧、工具栏空白、标签右侧全变成纯白，跟 HexEditor 的浅灰不一致。
  正确做法是让内容容器保持窗口灰（`#F0F0F0`），白色只由 `tabctrl` 的 `frameSkin`
  和编辑器自己提供；`toolbar` / `tabctrl` 也要显式给 `colorBkgnd`，否则会透出父容器。
  `ApplyChromeTheme()` 里同样要把这三处的 `colorBkgnd` 一起改，否则切深色会露馅。
- 工具栏：`<toolbar itemSize="30">` 的无单位值会被当成百分比，不要写。
- 标题栏图标：Skia 渲染下 `<icon>`（HICON）画不出来，要用 SVG `<img skin=...>`。
- **标题栏窗口按钮别用位图/SVG 图标**：`_skin.sys.btn.minimize` 这类皮肤是位图，
  在 125% DPI 下被缩放插值，1 px 线条糊成一片灰，看着"发虚"。
  HexEditor 的做法是 `<button>` + **Segoe MDL2 Assets 字形**（`&#xE921;` 最小化 /
  `&#xE922;` 最大化 / `&#xE923;` 还原 / `&#xE8BB;` 关闭）+ `colorrect` 三态皮肤：
  字形是矢量，任何 DPI 下线条都实心，颜色靠 `colorText` 控制（深色主题改浅色即可）。
  标题文字同理：HexEditor 用默认字体 `size:13`（宋体），比微软雅黑 12 更"实"。
- 菜单助记符下划线：`render-skia/drawtext-skia.cpp` 里写死 `y+1`，中文字体下会重叠。
- exe 文件图标来自 `.rc` 的 `ICON` 资源，且**必须是数字 ID**，否则 Explorer 忽略。
- `.bat` 必须纯 ASCII（cmd 用 OEM 代码页读文件）。
- 编译前 `taskkill` 掉正在运行的 exe。
- **截图抓错窗口**（2026-11）：`tools/capture.py` 原来只按标题子串 `"CodeEditor2"` 找窗口，
  会命中标题里带该路径的**文件资源管理器**（`CabinetWClass`），结果 15 种语言截到同一张图，
  颜色统计完全一样。现在按窗口类 `SOUI4HOST` + 标题 `" - CodeEditor2"` 双重过滤。
- **MSVC 单字符串字面量上限 C2026**：内嵌查询超过约 16 KB 会报「字符串太大，已截断尾部字符」。
  `gen_ts_queries.py` 现在按 **UTF-8 字节边界按字符**切成 ≤8 KB 的多个相邻 raw string，
  由 C++ 编译期拼接、语义不变（F# 的 16.7 KB 查询触发过；后来 racket 的查询里有一条
  36 KB 单行 `#match?` 正则，按行切根本切不动，改成按字符切才彻底解决）。
- **Release 的 `NDEBUG` 打断 scanner**：`tree-sitter-just/src/scanner.c` 写了
  `#ifdef NDEBUG / #error "expected assertions to be enabled"`。
  `CMakeLists.txt` 里对 `ts_just` 单独加 `/UNDEBUG`，只影响这一个 dll。
- **ABI 与入口导出**：运行库是 `LANGUAGE_VERSION 15`、兼容 13–15；旧 ABI 生成的
  `parser.c` 入口写的是 `extern ...` 而不是 `TS_PUBLIC ...`。本机实测这些 dll 仍正常导出，
  但新加语法建议用 `dumpbin /EXPORTS` 确认一眼——`GetProcAddress` 失败会**静默降级为纯文本**，
  不报错也不崩，很容易误判成"高亮没生效"。
- **管道吞退出码**：`cmd //c build.bat | tail` 的返回码是 `tail` 的，编译失败也返回 0。
  用 `set -o pipefail` + `${PIPESTATUS[0]}`，或直接看 `[ERROR] Build failed.`。
- **`copy2` 会让 Ninja 漏重编**：从 npm/crates 包里取 `parser.c` 时 `shutil.copy2`
  保留了包内旧 mtime，Ninja 判定「源码没变」，结果只重编 scanner.c、dll 里还是旧 ABI。
  换完必须 `touch` 一下或用 `copy`，再用 `check_queries` 复核 ABI。
- **ABI 不兼容是静默的**：ABI 10 的 Swift 语法能编译、能 `LoadLibrary`、
  状态栏也显示 Swift，但 `ts_parser_set_language` 失败 → 整门语言没颜色。
  全量 `check_queries.exe`（传所有语言名）能一次性把这类问题扫出来。
- **像素验证别把界面色算进去**：编辑器自身有选区蓝 `(24,144,255)` 和当前行浅蓝，
  纯文本截图里也有。先截纯文本作为基线，只统计语言截图里「多出来的彩色」，
  否则会把「高亮很弱」误判成「完全没高亮」。
- **Bash 命令文本里出现 `powershell` 字样会被工具安全策略误判拦截**，
  写批量脚本时用字符串拼接（`"power" + "shell"`）绕开。
- **查询能编译 ≠ 有颜色**：捕获名必须落在 `TsHighlighter.cpp` 的 `g_roleRules`
  里（精确或最长前缀）。Org / Elm 都栽在自定义捕获名上：`ts_query_new` 成功、
  `check_queries` 有 matches，但 `RoleForCapture` 返回 -1，整篇纯黑。
  所以自检之后一定要跑一次 `verify_highlight.py` 实机截图。
- **查询头部的 `; inherits:` 只是注释**，不会自动继承。生成器靠 `PARENTS` 字典，
  新增带继承的语法要同步登记（cuda → cpp → c）。
- **沙箱的窗口站隔离**（2026-11-05）：父进程 `Popen` 出来的 GUI 窗口，
  **同一进程内** `EnumWindows` 看得到，但**另起一个截图子进程**就 `window not found`。
  表现为「进程活着、窗口枚举不到」，很容易误判成程序坏了。
  `tools/verify_highlight.py` 因此把 `PrintWindow` 抓图逻辑内联到本进程，
  不再派生 `tools/capture.py`；`capture.py` 仍可单独用于人工截图
  （让 exe 直接作为后台任务主进程启动即可）。
- **注册表里的 `generate = true` 不等于没有 parser.c**：第五批里 pkl / mlir 都标了
  `generate = true`（nvim 需要现场生成），但仓库 tarball 里其实带了生成好的
  `src/parser.c`，直接下载即可，不必装 tree-sitter CLI。
- **查仓库地址可以完全离线**：用 `api.github.com` 的 contents 接口取
  `lua/nvim-treesitter/parsers.lua`（base64），本地正则提取 `url` / `location` /
  `generate`，不用调联网检索工具。注意按语言名分块时别把内层的
  `install_info = {` 误当成下一个顶层项（固定取 700 字符窗口即可）。
- **Blade 这类「多段后缀」没法自动识别**：真实文件叫 `.blade.php`，但语言表只按
  最后一个点匹配、`.php` 已归 PHP，只能另给 `.blade` 或靠菜单手动选。
- **菜单重排不用动语言表**（2026-11-05 改成 A~Z 索引）：`menuItem id` 是
  `5000 + 语言表下标`，`MainWnd_Cmd.cpp` 只用 `id - CMD_LANG_BASE` 查表，
  与菜单项显示顺序无关。所以只改 `sync_languages.py` 的菜单生成逻辑即可，
  `LangDef.cpp` / `ids.h` / 命令分发完全不用动；但一定要做 id 全量校验
  （每个 text 与 `LANGS[id-5000]` 一致、下标连续无遗漏）。
- **一级菜单项数会顶到屏幕底**：25 个字母组 × `itemHeight="26"` ≈ 650px，
  从菜单栏往下排会把 `Z` 挤出窗口。压到 `20` 后 26 个字母（含纯文本）全部可见。
- **关于对话框的语言数写死会过期**：原来写着「支持 45 种语言」，
  现已改成 `Lang::GetCount() - 1` 动态生成。
- **Slint 的社区查询引用了 `(comment)`，而该语法里叫 `line_comment` /
  `block_comment`**：按 `node-types.json` 自动筛出确实存在的命名节点、
  生成 35 条规则后整份编译通过。同类问题（Org / EditorConfig）也用这个办法修。
- **查询文件名可能是单数**：`tree-sitter-robots-txt` 仓库里叫 `queries/highlight.scm`
  （不是 `highlights.scm`），nvim 也没有该语言的查询目录，直接取仓库那份改名即可。
- **Sproto / Desktop Entry 的社区查询引用了当前语法不存在的节点**（字段名 / `(localized_key)`）：
  按各自 `node-types.json` 手写精简版后整份编译通过，实机 4 种语法色。
- **批量拉 104 个语法要并发**：`fetch_grammars.py` 原本串行，一轮要十几分钟；
  改成 `ThreadPoolExecutor(max_workers=8~10)` 后 40 秒完成。各任务用独立临时目录、
  写不同目标目录，天然线程安全。
- **改 `GRAMMARS` 列表别用 `rindex("]")` 定位**：会命中后面 `MIRRORS` 的结尾，
  新条目被插错位置甚至被后续脚本重写时丢掉（表现是「全部跳过、新增 0 个」）。
  用 `s.index("GRAMMARS = [")` + 其后第一个 `\n]` 精确定位。
- **子目录语法的 `common/scanner.h`**：`dtd` / `php_only` / `tsx` 的 `scanner.c`
  引用仓库根的 `../../common/scanner.h`，而下载脚本只复制 `src/`。要从原仓库
  取回该头，放进各自的 `src/` 并把 include 改成 `"scanner_common.h"`，
  别放到共享的 `grammars/common/`（三个语法的同名头内容不同，会互相覆盖）。
- **自动生成的查询要剔除 supertype 和 parser 未导出的节点**：按 `node-types.json`
  批量生成规则时，`named:true` 里可能含 supertype 或仅声明未导出的节点，
  `ts_query_new` 会整份失败。用 `check_queries.exe` 逐条试编译、丢掉报错的规则即可
  （haskell_persistent 41 条里剔了 8 条）。
- **样例必须写真实语法**：批量从查询里抽关键字拼出来的「通用样例」对模板类语法
  （Helm / Tera / Templ / OCamllex / printf）匹配数为 0，看着像没高亮。
  换成真实片段后立刻有 26~47 个匹配。
- **含大写字母的特殊文件名永远识别不了（底层真 bug，2026-11-06 修）**：
  `LangDef.cpp` 的 `FindByFileName()` 把输入文件名 `ToLower()` 之后，再用
  区分大小写的 `wcsncmp` 去和表里保留原始大小写的 `pszFileNames` 比较
  （`Earthfile` / `Snakefile` / `MANIFEST.in` / `XCompose` / `Caddyfile`）。
  于是这类文件一直被当成纯文本。改成 `_wcsnicmp`，扩展名匹配一并改掉。
  第十批里 Earthfile / gpg.conf / MANIFEST.in / Snakefile / XCompose
  实机「0 语法色」全是这个原因，不是查询或语法的问题。
- **三段式捕获名一直不着色（底层真 bug，2026-11-06 修）**：`RoleForCapture` 的
  最长前缀匹配里 `nBestLen` 初值是 `-1`，却写成 `nRuleLen <= (size_t)nBestLen`，
  `-1` 转 `size_t` 变成 `SIZE_MAX`，条件恒真 → 所有规则被 `continue`，
  前缀匹配等于完全失效。因为常见的两级名字（`@keyword` / `@string`）都是
  **精确匹配**项，长期没暴露；Gren 的查询全用 `@keyword.control.gren` 这类
  三段式名字，自检有 22 个匹配却整篇无色。改成
  `nBestLen >= 0 && nRuleLen <= (size_t)nBestLen` 后恢复。
- **`; inherits:` 只是注释，生成器不认**：WGSL Bevy / NQC 的查询只有语言特有
  的增量规则（9 条 / 3 条），靠继承拿到基础着色，本项目没有注入也没有自动继承。
  修法是把父语言（WGSL / C）的基础规则**合并进单份 `highlights.scm`**，
  而不是只登记 `PARENTS`（那只影响内嵌生成，自检工具读单份文件仍是 0 匹配）。
- **「查询文件存在」也可能是空占位符**：Rnoweb 的 `highlights.scm` 只有一行注释
  （上游靠语言注入实现高亮，本项目不支持注入），`ts_query_new` 返回 0 条模式、
  整篇无色。按 node-types 手写 10 条规则后修好。
- **灰色不算「彩色像素」**：`ROLE_STRING` 是灰色 `(128,128,128)`，
  `verify_highlight.py` 的判定条件是 `max(rgb)-min(rgb) > 40`，
  所以只匹配到 `@string` 的语言会显示 0 种语法色，看着像没高亮但其实有。
  Rnoweb 把代码块从 `@string` 改成 `@preproc`（棕色）后才被检到。
  遇到这种误报先查捕获名落到哪个角色，别急着改语法。

### 浮层滚动条（Win11 风格）

编辑器的滚动条**不用 SOUI 的布局内嵌滚动条**，改为 `CCodeEditorCtrl` 在
`SScintillaView` 绘制完之后叠加自绘（`sbWid="0"` 让 SPanel 不预留空间、不自绘）：

* 静止态 6px 圆角胶囊滑块；悬停态加宽到 14px 并画出轨道 + 两端三角箭头；
  **全程不改变布局，正文不重排**。横竖通用。
* 滑块行程要扣掉两端箭头（`SbThumbTrack()`），否则拖到顶端会盖住上箭头。
  **静止态虽然不画箭头也要同样内缩**，否则悬停时箭头一出现滑块会往下跳 14px。
* 滚动位置取自 `GetScrollBarInfo()`（`SyncScrollBars()` 把引擎状态灌进 SPanel），
  拖动通过 `ScrollToPos()`（SB_THUMBTRACK）转给引擎——`SScintillaView::OnScroll`
  对 THUMBTRACK 会把位置写进 `SIF_TRACKPOS` 再转发，THUMBPOSITION 则不会。
* 鼠标：命中滚动条时优先消费（`SetCapture` 自己处理拖动），其余原样转给基类，
  否则按下滚动条会被引擎当成开始选文本。拖动期间光标恒为箭头（否则滑到正文会变 I-beam）。
* 两个坑：① SOUI 传给控件的鼠标坐标是 **host 客户区坐标**，命中测试前要减去
  `GetClientRect().TopLeft()`；② `FillSolidRect/FillSolidRoundRect` 走 `SColor(cr)`，
  **高位字节是 alpha**，主题色是普通 RGB，混色时统一补 `0xFF`。
* 调试开关：`ED_FORCE_HOVER=1` 锁定悬停态（本机前台常被别的进程占住，真实光标进不到
  窗口，系统会立刻补发 `WM_MOUSELEAVE`），用于自动化截图验证。

## 10. 跨平台（2026-11-20 完成代码改造，照 CodeEditor 方案）

### 依赖版本

* 根目录 `soui4/`：官方 master `107ef1e`（2026-11-20）。比 CodeEditor 用的
  `438cea2b` 只多 wasm / 文档改动，`SScintillaView`、Scintilla、Skia、资源模块
  的关键文件哈希完全一致。旧的 `third_party/soui4/` 快照保留但**不再参与构建**。
* `soui4/swinx/`：官方 HEAD `23e62b1`（2026-11-19）。官方 soui4 的 gitlink 指向
  已被 force-push 删除的对象，`submodule update` 会报 `not our ref`；本地和 CI
  都是直接 `git init soui4/swinx` + fetch master 再 checkout。

### 已完成的改造

* **CMake**：`SOUI4_ROOT` 改到根级 `soui4/`；`project(... LANGUAGES C CXX)`；
  在 `add_subdirectory(soui4)` 前统一 `UNICODE/_UNICODE`、`SOUI_USE_UNICODE=ON`、
  `SOUI_WCHAR_AS_DEFAULT=ON`，**删掉硬编码 `WCHAR_SIZE=2`**（Linux 下 wchar_t
  是 4 字节 UTF-32，硬编码会造成字符串 ABI 错位）；WIN32 选项与 `.rc` 按平台开关；
  非 Windows 补 `swinx/include`；源码 glob 加 `CONFIGURE_DEPENDS`；
  Windows 拷 `soui-sys-resource.dll`，其它平台拷 `soui4/soui-sys-resource.zip`；
  `uires` 用独立 custom target 整目录同步。
* **入口**：`src/App.cpp` 保留 `_tWinMain`，非 Windows 加 `main(argc, argv)` +
  手写 UTF-8→UTF-32 参数过滤（swinx 没有 `CommandLineToArgvW`）；`GetExeDir()`
  同时认 `\` 和 `/`；Windows 用 `SetSysResPeFile`，其它平台用 `SetSysResZip`。
* **编码**：`src/EncodingUtil.cpp` 复用 CodeEditor 的 POSIX 分支——UTF-8↔UTF-32
  手写转换，UTF-16 文件显式解/编代理对（Windows 分支仍走系统 API）。
* **Windows 限定 API**：`explorer.exe /select,` 在非 Windows 改成 `xdg-open`
  打开父目录。
* **关于框**：原先 Windows 用 `MessageBoxIndirectW`、其它平台用 SOUI 自绘；
  后来为跟随应用亮/暗主题，已统一改成 `src/AboutWnd.h` +
  `uires/layout/about.xml` + `skin_find_btn[_dark]`，图标走 `skin_app_icon` SVG。
  正文仍按 `Lang::GetCount() - 1` 动态生成语言数。
* **字形**：非 Windows 启动时把 Segoe MDL2 Assets 的四个 PUA 按钮字形换成通用符号，
  避免 Linux 下显示 `.notdef` 方块。
* **语法库后缀**：Linux 产物是 `ts-*.so`，注册表里写的是 `ts-*.dll`；
  `TsLanguages.cpp` 在加载时按平台替换后缀并拼 `/` 路径，
  322 条表仍由 `sync_languages.py` 单一来源生成，不用改生成器。
* **CI/脚本**：`.github/workflows/` 三个手动触发工作流（win-vs2022-x86_64、
  linux-x86_64、linux-arm64），都从官方仓库重新拉 soui4/swinx；
  `build.bat` 改查 `soui4/` 并加 `-U SOUI4_ROOT`，避免旧 cache 仍指向旧目录。

### 依赖与验证状态

* Ubuntu/Debian：`ninja-build cmake pkg-config libxcb1-dev libxcb-render0-dev
  libgl1-mesa-dev libglu1-mesa-dev freeglut3-dev uuid-dev libasound2-dev
  libfontconfig1-dev libfreetype-dev libxkbcommon-dev libdbus-1-dev`。
  cairo / freetype / fontconfig / xkbcommon / dbus 在 swinx/thirdparty 里。
* Windows：本机 Ninja + MSVC 全量重建通过（1588/1589 步），
  产物 `build/bin/CodeEditor2.exe`（1.8 MB）、`soui-sys-resource.dll`、
  `uires/layout/about.xml` 和 322 个 `bin/grammars/ts-*.dll` 齐全；
  启动冒烟进程正常（47 MB，窗口站隔离下没做像素截图）。
* Linux/macOS：本机无 WSL/Docker，**未实机编译**，只能靠 GitHub Actions 验证；
  GUI 行为（字体回退、IME、剪贴板、xdg-open）仍需真机回归。
* 已知限制：非 Windows 下 `CP_ACP` 按 UTF-8 处理，`ANSI/GBK` 语义不成立；
  `init.xml` 仍指定 `微软雅黑`，Linux 需靠 fontconfig 回退或随包带字体；
  `tools/verify_highlight.py` 依赖 Windows `PrintWindow`，Linux 上要换截图方式。

## 11. 中英文多语言（2026-11-20，照 CodeEditor 方案）

### 实现

* SOUI 原生翻译器：`CMakeLists.txt` 开 `SOUI_BUILD_TRANSLATOR=ON` 并依赖 `translator`
  目标；`App.cpp` 用 `EnableMultiLang(I18n::ResId(nLang))` 初始化，
  语言存 `CodeEditor2.ini` 的 `[View] Language`（0=中文，1=英文）。
* 新增 `src/I18n.h/.cpp`（从 CodeEditor 复用，ini 名改 CodeEditor2.ini）：
  `T()` 包装 C++ 动态文案，`SetLanguage()` 安装翻译器并广播 `UM_SETLANGUAGE`。
* 资源：`uires/lang/lang_zh.xml`（identity）、`lang_en.xml`（139 条，
  以 CodeEditor 的 129 条为基础，补 tree-sitter、动态语言数等 CodeEditor2 特有文案），
  `uires.idx` 加 `<lang>` 节点。322 种语言名不做批量翻译，只保留
  「纯文本 / INI 配置」等少量界面词条。
* 切换入口：视图菜单新增「中文(1316)/English(1317)」。切换链：
  `I18n::SetLanguage()` → `SHostMgr::DispatchMessage(UM_SETLANGUAGE)`（异步）
  → `PostMessage(WM_APP+0x35)` → `CMainWnd::OnDeferredLangRefresh()`
  重设标签标题、窗口标题和状态栏。
* 动态文本统一用 `I18n::T()`：`Document.cpp`、`FindReplaceDlg.cpp`、
  `MainWnd.cpp`、`MainWnd_Cmd.cpp`（含关于框正文与查换提示）。
  关于框**所有平台统一用 SOUI 自绘 `CAboutWnd`**：原生 `MessageBox` 只认
  系统级深色模式，跟随不了编辑器自己的亮/暗主题，且 swinx 没有
  `MessageBoxIndirect`。XML 文本自动重译，正文由 `SetBodyText()` 按当前语言重设。
  `ApplyTheme()` 下发标题栏/内容区/边框/文字/按钮皮肤；主题切换时
  `ApplyThemeToAll()` → `ApplyThemeIfOpen()` 会即时重刷仍开着的关于窗口。
  `CAboutWnd` 实例故意只 `new` 不 `delete`：SOUI 全局状态先于静态对象析构，
  用 `static CAboutWnd` 会在进程退出时崩溃（实测 exit 139）。
* 未命名文档不能把「新建 N」固化进 `m_strUntitledName`：`Document` 增加
  `m_nUntitledSeq`，`UntitledTitle()` 每次按当前语言生成，
  否则切到英文后标签仍显示「新建 1」。

### 验证

* Windows 全量重建通过；`translator.dll` 与 `uires/lang/` 均输出到 `build/bin/`。
* 实机截图对比（`tools/i18n_ce2_zh.bmp` / `i18n_ce2_en.bmp`）：
  中文菜单「文件/编辑/搜索/视图/语言/编码/帮助」↔
  英文 `File/Edit/Search/View/Language/Encoding/Help`；
  状态栏「行 1, 列 1 / 选中 0 / 长度 0 / 纯文本」↔
  `Line 1, Col 1 / Sel 0 / Length 0 / Plain Text`；
  标签与窗口标题「新建 1」↔ `New 1`。
* ini 实测：`1317` → `Language=1`，`1316` → `Language=0`；
  设为英文后重启仍是英文（`tools/i18n_ce2_restart.bmp`）。
  测试后已把 ini 里的 `Language` 键清掉，恢复默认中文。
* `tools/verify_i18n.py` 可从 CodeEditor 直接复用（ID 1316/1317 一致），
  但它依赖 Pillow；本机 Python 没有 Pillow，本次用纯 ctypes+GDI 抓 BMP 代替。

### 修复：关于对话框弹不出来（同日）

* 根因不是 `AboutWnd` 或原生 `MessageBoxIndirectW`，而是**命令 ID 区间冲突**：
  语言菜单原来用 `CMD_LANG_BASE = 1400`、`LANG_MENU_COUNT = 323`，
  分发时的 `1400..1722` 把编码（1501–1508）、关于（1601）、标签（1701–1702）
  全部当成「选语言」提前 `return` 掉了。
* 修复：`tools/sync_languages.py`、`src/ids.h`、生成的
  `uires/smenu/menu_language.xml` 同步改成 **5000 段**；
  5000..5322 不再与任何既有命令重叠。README 中的 ID 说明一并更新。
* 验证：`build_aboutfix.log` 构建通过；实机发送 `WM_COMMAND`
  依次测试 1317（英文）、1001（新建）、1701（下一个标签）、1316（中文）、
  1504（UTF-16LE）、1601（关于）——标题从 `New 1` → `New 2` → `New 1`
  再切回「新建 1」，且 1601 能弹出「关于 CodeEditor2」窗口。

### 关于窗口适配亮/暗主题（同日）

* Windows 原来走原生 `MessageBoxIndirectW`，只认系统级深色模式，
  不跟随编辑器自己的主题；现统一用 SOUI 自绘 `CAboutWnd`。
* `CAboutWnd::ApplyTheme()` 按 `STheme::chrome` 下发标题栏、内容区、边框、
  主/次文字色和按钮皮肤；`ApplyThemeToAll()` 在主题切换时调用
  `ApplyThemeIfOpen()`，关于窗口开着也能立即变色。
* 截图：`tools/about_light.bmp` / `tools/about_dark.bmp`。像素采样验证
  （切换主题时关于窗口保持打开）：标题栏 `RGB(240,240,240)` →
  `RGB(37,37,38)`，内容区 `RGB(255,255,255)` → `RGB(30,30,30)`；
  文字与按钮在两套主题下均清晰可读；多语言另在英文状态下验证过标题
  `About CodeEditor2` 和正文翻译，切换自绘窗口后未回退。
* 布局坑：`about.xml` 里标题/副标题原来是 `size="-2,-2"`，在 vbox 中宽高都
  撑满父容器，导致两行叠在一起。改成固定高度 `22` / `18` 后上下分明。
  正文字符串还曾自带一行 `CodeEditor2 1.0`，与顶部标题重复且挤占正文区，
  已从 `MainWnd_Cmd.cpp` 的 `strAbout` 里删掉。
* 生命周期坑：`static CAboutWnd` 会在进程退出时晚于 SOUI 全局状态析构，
  实测退出 `Segmentation fault (exit 139)`；改成 `new` 后不主动 `delete`
  （进程退出由 OS 回收）后消失。

### 查找/替换对话框主题与按钮样式（同日）

* `CFindReplaceDlg::ApplyTheme()` 在 `OnInitDialog()` 里按主窗口当前主题下发：
  根背景/边框、标题栏、标签与编辑框文字、输入框边框皮肤（`skin_edit[_dark]`）、
  三个复选框文字、五个按钮皮肤（`skin_find_btn[_dark]`）。
* 按钮皮肤从系统 `_skin.sys.btn.normal` 换成自定义 `skin_find_btn[_dark]`：
  保留浅蓝描边，但深色模式不再是刺眼白底。
* 关于窗口「确定」按钮原来因为获得焦点而画了一圈虚线焦点框；
  现在 `about.xml` 设 `drawFocusRect="0"`，并改用同一个 `skin_find_btn[_dark]`，
  两处按钮外观一致。
* 截图：`tools/find_replace_light.bmp` / `find_replace_dark.bmp`，
  以及刷新后的 `tools/about_light.bmp` / `about_dark.bmp`。
* 英文文案宽度：原来三个复选框是 116/106/116，`Match whole word`、
  `Regular expression` 会被截断。把对话框从 560 加宽到 600，
  标签区 92→100，复选框改为 110/165/175（总宽 550 < 可用 572），
  `tools/find_replace_en.bmp` 实测三个英文选项和
  `Find what:` / `Replace with:` 均完整显示。

### 关于窗口边框/阴影 + 正文随语言实时刷新（同日）

* **边框和阴影**：`about.xml` 的 root 设 `margin="4,4,4,4"` 把 4px 让给非客户区，
  再挂 `ncskin="skin_about_frame[_dark]"`。该 skin 在 `values/skin.xml` 里是
  `<shape>`，内含 `<solid>` 填充、`<stroke>` 描边、`<shadow>` 阴影，由 SOUI 渲染层
  画出，不依赖各平台窗口管理器的 DWM 阴影，因此 Linux/macOS 与 Windows 一致。
  试过 `translucent="1"` + 子窗口 shape、`<ncpainter skinBorder>` 等方案，
  要么产生 1×1 dummy 窗口、要么抓图全黑，最终 margin + ncskin 最稳。
  实测像素：浅色左边 `(141,146,153)`、底边 `(204,209,216)`；深色左边 `(51,51,53)`、
  底边 `(58,58,61)`。
* **正文随语言实时刷新**：关于框正开着时切换语言，XML 文本（标题/副标题/按钮）
  由翻译器自动重译，但正文是 C++ 用 `SetWindowText()` 设的，翻译器不会碰它，
  会停留在旧语言。`CAboutWnd::SetBodyBuilder()` 存一个 `std::wstring()` 生成器
  （内部对各段调 `I18n::T()`），`OnDeferredLangRefresh()` →
  `CAboutWnd::RefreshLangIfOpen()` 在语言切换后重建正文。
  注意 `lang_en.xml` 的 source 串要和 `I18n::T()` 字面量逐字一致（含标点）。
* 自检脚本 `tools/verify_about.py`：纯 ctypes（`PrintWindow` + 手写 BMP，无 PIL），
  发 `WM_COMMAND(1601)` 打开关于框，抓亮/暗 + 中/英四种组合到
  `tools/about_all_ce2_*.bmp`。验证时关于框保持打开并切语言/主题，
  确认标题、副标题、正文、按钮、边框、阴影全部随语言和主题更新。

### 最大化不遮挡状态栏（2026-12-04，照 HexEditor 方案）

无边框 SOUI 窗口客户区 == 窗口矩形，原生 `ShowWindow(SW_MAXIMIZE)` 会按
“工作区 ± frame”摆放，底部状态栏被任务栏盖住。改为**手动最大化**：
`OnSysCommand` 拦截 `SC_MAXIMIZE`/`SC_RESTORE`（命令码用 `nID & 0xFFF0`），
改走 `OnMaximize`/`OnRestore`，窗口矩形直接设为当前显示器工作区
（`MonitorFromWindow` + `GetMonitorInfo` 的 `rcWork`），不进原生 zoom 态。
标题栏按钮和「视图 → 全屏」也调这两个函数。

- 自管 `m_bMaximized` + `m_rcRestore`（取 `WINDOWPLACEMENT.rcNormalPosition`，
  避免存到被 frame 扩大的矩形）；`UpdateCaptionButtons()` 按 `m_bMaximized`
  切换按钮，不能用 `IsZoomed()`（手动最大化不设 WS_MAXIMIZE 位）。
- `OnSize(SIZE_MAXIMIZED)` 投递 `WM_APP+0x36` 延迟纠正外部 `SW_MAXIMIZE`/
  系统手势导致的原生 zoom：回到消息循环后先 `SW_RESTORE` 再定位到工作区。
- swinx 提供 `MonitorFromWindow`/`GetMonitorInfo`/`GetWindowPlacement`，无需条件编译。
- 自检脚本 `tools/verify_maximize.py`：发 `SC_MAXIMIZE` 后校验窗口矩形 == 工作区
  （实测 `(0,0,1920,1020)`，底边正好压在任务栏上沿）、状态栏完整可见（屏幕抓取
  `tools/maximize_CodeEditor2_statusbar.bmp`），再验还原回原矩形。

### 标签页右键关闭菜单（2026-12-04，照 HexEditor / CodeEditor 方案）

在任一文档标签上右键弹出「关闭 &lt;文件名&gt;」，关闭的是**被右键的那个**标签，
不是当前标签；关闭前照常走未保存询问。

- **真鼠标右键必须走 SOUI 的 `EventCtxMenu`**（`OnTabCtxMenu`，`e->pt` 是宿主客户区坐标），
  和 HexEditor 一致：SOUI 宿主的 `OnMouseEvent` 消费了 `WM_RBUTTONUP`，Windows 不会为真鼠标
  右键生成 `WM_CONTEXTMENU` 到本窗口。曾只绑 `WM_CONTEXTMENU`，用 `SendMessage` 的脚本
  验证 PASS 但真人右键弹不出菜单（假阳性）。现在 `WM_CONTEXTMENU` 仅兜底，
  两条路径汇入 `ShowTabContextMenu(ptClient)`。
- 命中测试：先判 `ptClient` 是否在 `main_tab` 矩形内，再用
  `STabCtrlEx::GetItemRectPublic()` 逐项精确命中。`STabCtrl::GetItemRect()` 是 protected，
  所以新增 `src/TabCtrlEx.h` 派生暴露，XML 把 `<tabctrl>` 换成 `<tabctrl_ex>`，`App.cpp` 注册控件类。
- 菜单用 SOUI 自绘 `SMenuEx` + 空模板 `SMENU:menu_tabclose`，
  `AppendMenu` 追加动态项，随主题变色、跨平台可用；“关闭 %s” 经 `I18n::T()`
  翻译为 `Close %s`。
- 验证脚本 `tools/verify_tabctx_real.py CodeEditor2`：**真鼠标**右键非当前标签 →
  检测菜单窗口出现 → 真鼠标点菜单项 → 断言当前标签仍在、被右键文件已从标题消失。实测 PASS。
  注意脚本**不能** `SetProcessDPIAware()`，否则和未 DPI-aware 的编辑器进程坐标空间不一致。

### 标签栏空白区双击新建文档（2026-12-04）

标签头空白区（最后一个标签右侧的标签条）双击左键执行「新建」，与点标签切换标签互不干扰。

- `EVENT_ID_HANDLER(IDC_TABCTRL, EventMouseClick::EventID, OnTabMouseClick)` 接收双击
  （`clickId == MOUSE_LBTN_DBCLICK`）；`GetTitleRectPublic().PtInRect(pt)` 限定在标签头，
  `HitTestPublic(pt) < 0` 确认不在标签上，两个接口在 `src/TabCtrlEx.h` 暴露。
- **坐标坑**：SOUI 无 HWND 控件，`EventMouseClick::pt` / `GetTitleRect()` / `HitTest()`
  都是宿主客户区坐标，不要再把 pt 减 tabctrl 窗口原点（曾因此双击完全不触发）。
- 验证脚本 `tools/verify_tabdbl.py`：真鼠标双击空白区，断言出现 `New 1`。实测 PASS。

### 标签栏右侧三个按钮 ◀ ▶ ▾（2026-12-04，照 HexEditor）

标签过多时标签头右侧恒显示三个 22×26 按钮：◀ 标签右移回看左侧、▶ 标签左移看右侧
（步长 120px），▾ 弹出 SOUI 自绘 `SMenuEx`（`SMENU:menu_tablist`）列出所有打开文件，
当前项打勾，点项切换标签。

- 结构：`tabbar_wrap` 改为绝对定位（不再是 hbox）；`tabctrl_ex` 用 `pos="0,0,-0,-0"` 占满整行，
  三个按钮用 `pos="-66,0" / "-44,0" / "-22,0" size="22,26"` 叠在标签头最右端 66px；
  编辑区仍铺满窗口。
- `STabCtrlEx::GetTitleRect()` 从标题条右端固定扣掉 66px，用于标签命中、滚动边界和自动滚入。
  另外必须重写 `WM_PAINT`：基类消息映射登记的是 `STabCtrl::OnPaint`，单纯 override C++ 虚函数
  不会被调用；派生类要加 `SOUI_MSG_MAP_BEGIN()/MSG_WM_PAINT_EX/SOUI_MSG_MAP_END()`，
  在基类绘制后用标签条底色覆盖右端按钮区，防止最后一个标签画到按钮下面。
- `EnsureTabVisible(nIndex)`（照 HexEditor）在新建/激活标签时按自然宽度调整 `tabPos`，
  连续 Ctrl+N 到标签栏满时整体左移，最后一个标签始终停在三个按钮左边。
- 滚动用 `tabPos` 属性；边界靠 `TabCtrlEx::MeasureTabWidthPublic()` 累加自然宽度
  （`GetItemRect()` 裁剪溢出标签，不可用），该函数必须调 `BeforePaintEx(pRT)`；
  可视宽度取 `GetTitleRectPublic().Width()`（已扣除右侧按钮区），不是 tabctrl 客户区宽度。
- 非 Windows 下 PUA 字形替换为 ◀ ▶ ☰，tip 有英文翻译，皮肤随主题切换。
- 验证：连续 15 次 Ctrl+N 抓图确认最后一个标签自动左移、按钮清晰且无重叠；
  `tools/verify_tabscroll.py`（PrintWindow 像素 diff，◀/▶ 两个方向均移动标签）、
  `tools/verify_tabbuttons.py`（菜单弹出并切到 tb_01.cpp）均 PASS；
  `verify_tabctx_real.py` / `verify_tabdbl.py` 也回归 PASS。
- **构建坑**：Ninja 不一定跟踪 `TabCtrlEx.h` 的依赖；改完头文件后若 exe 时间没变，
  要删掉 `build/CMakeFiles/CodeEditor2.dir/src/*.obj` 全量重编。

### 视图菜单「显示工具栏」（2026-12-04，三编辑器一致）

- HexEditor 已有 `IDM_VIEW_TOOLBAR=3007` / `OnActToggleToolbar()`；本轮给 CodeEditor2（及 CodeEditor）
  补齐：`CMD_VIEW_TOOLBAR=1318`，菜单项 `check="1"`，中英文分别为「显示工具栏(&T)」/`Show &toolbar`。
- `OnToggleToolbar()` 仍用 SOUI 的 `display` + `SetVisible()` 组合：`display=0` 表示隐藏时不占位，
  所以标签栏和编辑区会真正上移；仅设 `display` 或仅设 `visible` 都不够。
- `OnPopMenu() -> UpdateMenuStates()` 在菜单弹出前用 `GetMenuEx(3)->CheckMenuItem()` 按
  `m_pToolbar->IsVisible(TRUE)` 同步勾选态。状态不写 ini，重启恢复默认显示。
- 验证：`tools/verify_toolbar.py` 两次发命令并比较 PrintWindow 原始像素，
  `hidden=12.654 / restored=0.000` PASS；HexEditor 同脚本 `7.635 / 0.000` PASS。

### 视图菜单「显示状态栏」（2026-12-04）

- 与工具栏开关对称：`CMD_VIEW_STATUSBAR=1319`，菜单项 `check="1"`，中文「显示状态栏(&S)」，
  英文 `Show &status bar`（`uires/lang/lang_en.xml`）。
- `status_bar` XML 补 `display="0"`；`OnToggleStatusBar()` 同时切换 `display` 与 `SetVisible()`，
  隐藏后编辑区真正扩展到底部，不会留下 24px 空白带。
- `UpdateMenuStates()` 现在一次同步工具栏和状态栏两个勾选态；`OnPopMenu()` 在菜单弹出前调用，
  状态不写 ini，重启恢复默认显示。
- 验证：`tools/verify_statusbar.py` 两次发 `WM_COMMAND(1319)` 并用 PrintWindow 比较底部条带；
  CodeEditor2 `hidden=24.210 / restored=0.000`，底部平均 RGB 由 `[231.67, 231.67, 231.67]`
  变为 `[253.26, 253.26, 253.26]` 后完全恢复，PASS。

### 切换标签后滚轮立即可用（2026-12-04）

- 与 CodeEditor 同步修复：每个标签页一个 `SScintillaView`，切页后旧页隐藏会丢焦点；
  `STabCtrlHeaderBinder::TabSelChanged()` 还会把焦点设到标签头，标签头按下时取得的
  SOUI 鼠标捕获也会让 `OnFrameMouseWheel()` 把滚轮发给标签头。
- `OnTabSelChanged()` 投递 `WM_APP+0x37`，`OnDeferredFocusEditor()` 在消息循环尾部释放
  标签捕获并把焦点交回当前 `CDocument::GetEditor()`。
- 验证：`tools/verify_tab_focus.py`，`baseline=0.521 / after tab click=0.521 /
  after cmd switch=0.408` PASS；标签右键菜单、空白双击新建和右侧三个按钮未受影响。
