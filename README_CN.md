# CodeEditor2 — 基于 SOUI4 + tree-sitter 的跨平台文本编辑器

[English](README.md) | 中文

一个用 [SOUI4](https://gitee.com/setoutsoft/soui4)（跨平台 C++ DirectUI 框架，GitHub 镜像：[soui4/soui](https://github.com/soui4/soui)）写的文本 / 代码编辑器。
编辑区控件同样是 **Scintilla**（通过 SOUI 的 `SScintillaView` 承载），但与姊妹项目 [CodeEditor](https://github.com/kpld/CodeEditor)（使用 Scintilla lexer 着色）不同，**这里的语法高亮与代码折叠由 [tree-sitter](https://tree-sitter.github.io/tree-sitter/) 完成**：文档在后台线程中被增量解析为真正的语法树，高亮由 tree-sitter 的 highlight 查询驱动。语言注册表共 **322 种语言**，远超 lexer 方案的覆盖范围。

## 1. 功能

| 方面 | 能力 |
| --- | --- |
| 高亮 | tree-sitter 增量解析（后台工作线程）、322 种注册语言的语法树级高亮、基于语法树的代码折叠 |
| 语法库 | 每种语言一个可加载库（Windows 下为 `ts-<lang>.dll`，入口 `tree_sitter_<lang>`），按需加载；高亮查询内嵌进二进制（`src/ts/TsQueries.h`，由 `tools/gen_ts_queries.py` 生成），不依赖外部查询文件部署 |
| 标签页 | 多标签编辑、标签列表 / 关闭菜单、每标签独立文档状态 |
| 编辑 | 撤销 / 恢复、复制当前行、删除当前行、当前行上移 / 下移、切换行注释、块注释 / 取消块注释、大小写转换、增减缩进、清理行尾空格 |
| 查找 | 查找与替换对话框 |
| 编码 | UTF-8、UTF-8 with BOM、ANSI（本地代码页）、UTF-16 LE / BE；换行符 CRLF（Windows）与 LF（Unix）互转 |
| 主题 | 浅色 / 深色主题 |
| 界面语言 | 中文 / 英文 |

## 2. 构建

本仓库**不内嵌**三项外部依赖，构建前先备齐：

```bash
# 1) SOUI4 放到 soui4/
git clone https://gitee.com/setoutsoft/soui4.git soui4
# 海外可用 GitHub 源（同一代码库）：
# git clone https://github.com/soui4/soui.git soui4
git -C soui4 submodule update --init   # swinx 子模块，Linux / macOS 需要

# 2) tree-sitter 运行库放到 third_party/tree-sitter/
git clone https://github.com/tree-sitter/tree-sitter.git third_party/tree-sitter

# 3) 语法放到 third_party/grammars/tree-sitter-<lang>/
#    每种语言一个语法仓库，例如：
git clone https://github.com/tree-sitter/tree-sitter-cpp.git third_party/grammars/tree-sitter-cpp
#    实际构建的语法集合由 CMakeLists.txt 中的 TS_GRAMMARS 列表决定；
#    新增语言后还要把它加进 tools/gen_ts_queries.py 并重跑该脚本，
#    刷新内嵌的高亮查询。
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

## 3. 许可

本项目以 [MIT 许可证](LICENSE) 发布。

第三方组件保留各自的许可证：

- [SOUI4](https://gitee.com/setoutsoft/soui4)——见 SOUI4 仓库。
- [Scintilla](https://www.scintilla.org/)——编辑区控件，库本体来自 SOUI4 的 `third-part/Scintilla`。
- [tree-sitter](https://github.com/tree-sitter/tree-sitter) 及其各语法仓库——各语法保留自己的许可证（多为 MIT）。
