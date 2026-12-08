# CodeEditor2 — 基于 SOUI4 + tree-sitter 的跨平台文本编辑器

[English](README.md) | 中文

一个用 [SOUI4](https://gitee.com/setoutsoft/soui4)（跨平台 C++ DirectUI 框架，GitHub 镜像：[soui4/soui](https://github.com/soui4/soui)）写的文本 / 代码编辑器。
编辑区控件是 **Scintilla**（通过 SOUI 的 `SScintillaView` 承载，并切换到容器模式），但与姊妹项目 [CodeEditor](https://github.com/kpld/CodeEditor)（使用 Scintilla lexer 着色）不同，**这里的语法高亮由 [tree-sitter](https://tree-sitter.github.io/tree-sitter/) 完成**：文档在后台线程中被增量解析为真正的语法树，只对可见区着色。语言表共 **322 种语言**，远超 lexer 方案的覆盖范围。

## 1. 功能

| 方面 | 能力 |
| --- | --- |
| 高亮 | tree-sitter 增量解析（后台工作线程）、只着色可见区、高亮查询内嵌进二进制（`src/ts/TsQueries.h`，由 `tools/gen_ts_queries.py` 生成）、查询谓词（`#match?`、`#eq?`、`#any-of?` 等）在高亮器内求值、查询与语法版本不同步时逐条模式降级编译 |
| 语法库 | 每种语言一个可加载库（Windows 下 `ts-<lang>.dll`，Linux 下 `ts-<lang>.so`），按需加载；缺库时该语言自动降级为纯文本；322 份合计约 260 MB 只读解析表，因此刻意**不**链进 exe（0.95 MB），不用的可以直接删 |
| 文件与标签 | 多标签编辑；退出时恢复会话（打开的文件、窗口位置、视图选项存 `CodeEditor2.ini`）；命令行多文件打开（`CodeEditor2.exe a.cpp b.py`）；拖放文件到窗口打开；标签右键关闭被右键的标签；标签栏空白区双击新建；标签溢出滚动按钮 + 标签列表菜单 |
| 编辑 | 撤销 / 恢复、复制当前行、删除当前行、当前行上移 / 下移、切换行注释、块注释 / 取消块注释、大小写转换、增减缩进、清理行尾空格 |
| 查找 | 查找与替换（区分大小写 / 全词 / 正则）、查找下一个 / 上一个、全部标记、转到行 |
| 视图 | 行号、自动换行、空白字符与缩进参考线、当前行高亮、缩放、全屏、浅色 / 深色主题、浮层滚动条（Win11 风格，不引起正文重排）、中文 / 英文界面 |
| 编码 | UTF-8、UTF-8 with BOM、ANSI（本地代码页）、UTF-16 LE / BE；换行符 CRLF / LF / CR 互转 |

**代码折叠已实现但当前下线**（`kFoldingEnabled = false`，折叠菜单项已移除）：折叠层级由语法树算出（`src/ts/TsFold.cpp` 仍在源码树中），但 Scintilla 在超大文件（8 MB / 38 万行）上执行「全部折叠」要约 8 秒，体验不可接受，故暂时关闭。恢复方法见源码内注释。

## 2. 构建

本仓库**不内嵌**外部依赖，构建前先备齐：

```bash
# 1) SOUI4 放到工程根目录 soui4/
git clone https://gitee.com/setoutsoft/soui4.git soui4
# 海外可用 GitHub 源（同一代码库）：
# git clone https://github.com/soui4/soui.git soui4
git -C soui4 submodule update --init   # swinx 子模块，Linux / macOS 需要

# 2) tree-sitter 运行库放到 third_party/tree-sitter/
git clone https://github.com/tree-sitter/tree-sitter.git third_party/tree-sitter

# 3) 语法放到 third_party/grammars/tree-sitter-<lang>/
#    每种语言一个语法仓库。权威来源清单是 nvim-treesitter 注册表
#    （每条的 url，以及多语法合仓时的 location 子目录，
#    如 typescript/tsx、php/php_only）。
#    parser.c 的 ABI（LANGUAGE_VERSION）必须是 13–15，
#    更新一代的语法会被运行库在加载时拒绝。
```

然后构建：

```bash
# Windows（VS 2022）——或直接运行 build.bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor2

# Linux / macOS
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor2 -j$(nproc)
```

实际构建的语法集合由 `CMakeLists.txt` 中的 `TS_GRAMMARS` 列表决定；
任一语法的 `src/parser.c` 缺失都会在配置阶段直接报错。

## 3. 许可

本项目以 [MIT 许可证](LICENSE) 发布。

第三方组件保留各自的许可证：

- [SOUI4](https://gitee.com/setoutsoft/soui4)——见 SOUI4 仓库。
- [Scintilla](https://www.scintilla.org/)——编辑区控件，库本体来自 SOUI4 的 `third-part/Scintilla`。
- [tree-sitter](https://github.com/tree-sitter/tree-sitter) 及其各语法仓库——各语法保留自己的许可证（多为 MIT）。
