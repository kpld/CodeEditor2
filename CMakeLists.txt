# CodeEditor2 - 跨平台代码编辑器（SOUI4 + tree-sitter）
#
# 依赖：
#   soui4                    SOUI4 源码（git 仓库，含 swinx 子模块）
#   third_party/tree-sitter  tree-sitter 运行库（C 源码）
#   third_party/grammars     各语言的 tree-sitter 语法（parser.c / scanner.c）
#
# 与 CodeEditor 的区别：语法高亮由 tree-sitter 完成（见 src/ts/）。
# SOUI4 官方：https://gitee.com/setoutsoft/soui4
# 构建：cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
#       cmake --build build --target CodeEditor2
# Windows 也可直接运行 build.bat（内置 MSVC 环境，无需注册表）。
#
cmake_minimum_required(VERSION 3.16)
project(CodeEditor2 LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# 构建配置
# ---------------------------------------------------------------------------
set(CMAKE_CONFIGURATION_TYPES Debug Release)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()

set(SOUI4_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/soui4" CACHE PATH "SOUI4 源码根目录")
if(NOT EXISTS "${SOUI4_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR
        "未找到 SOUI4 源码：${SOUI4_ROOT}\n"
        "请先克隆：git clone https://gitee.com/setoutsoft/soui4.git soui4\n"
        "并初始化 swinx 子模块（见 README）。")
endif()

set(TS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tree-sitter"
    CACHE PATH "tree-sitter 运行库源码根目录")
if(NOT EXISTS "${TS_ROOT}/lib/src/lib.c")
    message(FATAL_ERROR "未找到 tree-sitter 运行库：${TS_ROOT}/lib")
endif()

set(TS_GRAMMAR_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/grammars"
    CACHE PATH "tree-sitter 语法目录")

# ---------------------------------------------------------------------------
# SOUI4 选项：必须在 add_subdirectory 之前设置。
# 与 CodeEditor 保持一致：内部字符串用 wchar_t，按 Unicode 构建。
# WCHAR_SIZE 不要手动定义：SOUI4 自己按平台设 2/4，硬编码 2 会让 Linux
# 下 wchar_t(4 字节) 与字符串内部宽度不一致。
# ---------------------------------------------------------------------------
add_definitions(-DUNICODE -D_UNICODE)
set(SOUI_WCHAR_AS_DEFAULT ON CACHE BOOL "" FORCE)
set(SOUI_USE_UNICODE ON CACHE BOOL "" FORCE)
# 只编译框架本身：关掉 SOUI4 自带的示例、游戏、工具、网络模块
set(SOUI_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_HTTPCLIENT OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_WS OFF CACHE BOOL "" FORCE)
set(SOUI_ENABLE_SPY OFF CACHE BOOL "" FORCE)
# 多语言：SOUI 的 translator 库提供 ITranslatorMgr（中英文切换必需）
set(SOUI_BUILD_TRANSLATOR ON CACHE BOOL "" FORCE)

# 所有产物统一输出到 bin，保证 exe 与 soui4/render/imgdecoder 的库同目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ---------------------------------------------------------------------------
# 引入 SOUI4（源码内嵌编译，与官方 demos 的构建方式一致）
# ---------------------------------------------------------------------------
add_subdirectory("${SOUI4_ROOT}" "${CMAKE_BINARY_DIR}/soui4")

# ---------------------------------------------------------------------------
# tree-sitter 运行库
#
# lib/src/lib.c 通过 #include 把其余 .c 全部包进来，因此只编译这一个文件，
# 否则会出现重复符号。
# ---------------------------------------------------------------------------
set(TS_LIB_SOURCES "${TS_ROOT}/lib/src/lib.c")
set(TS_INCLUDE_DIRS "${TS_ROOT}/lib/include" "${TS_ROOT}/lib/src")

# tree-sitter 运行库用了 _Static_assert 等 C11 特性，MSVC 默认按更早的方言编译 .c
if(MSVC)
    set_source_files_properties(${TS_LIB_SOURCES} PROPERTIES COMPILE_OPTIONS "/std:c11;/utf-8")
endif()

# ---------------------------------------------------------------------------
# tree-sitter 语法：每个语言编成一个独立 DLL
#
# 为什么不静态链进 exe：一份语法就是「LR 状态机表格化」的产物，12 份加起来
# 有 8.7 MB 只读数据（其中 cpp 一个就 3.4 MB），静态链接会让 exe 涨到 10 MB。
# 拆成 DLL 后 exe 回到 1.5 MB 左右，语法按需加载（首次用到某语言才 LoadLibrary），
# 用户还能自己删掉不用的语言 —— 缺哪个就少哪个高亮，其它功能不受影响。
#
# 语法仓库里 src/parser.c 是生成好的（无需 tree-sitter-cli），
# 部分语法还带外部扫描器 scanner.c。新增语言时：
#   1) 把仓库解压到 third_party/grammars/tree-sitter-<name>
#   2) 在下面 TS_GRAMMARS 里加名字
#   3) 在 src/ts/TsLanguages.cpp 的 g_tsLangs 表里加一行（dll 名 + 入口函数名）
#   4) 在 tools/gen_ts_queries.py 的 LANGS 里加名字并重新生成 TsQueries.h
# ---------------------------------------------------------------------------
set(TS_GRAMMARS
    c
    cpp
    c-sharp
    objc
    java
    kotlin
    scala
    swift
    go
    rust
    zig
    fsharp
    javascript
    typescript
    python
    ruby
    php
    lua
    powershell
    bash
    perl
    r
    dart
    groovy
    haskell
    ocaml
    julia
    clojure
    elixir
    erlang
    elm
    gleam
    rescript
    commonlisp
    racket
    nix
    nim
    d
    ada
    fortran
    matlab
    solidity
    gdscript
    vim
    pascal
    crystal
    v
    odin
    html
    css
    scss
    less
    vue
    svelte
    xml
    astro
    jsdoc
    graphql
    markdown
    qmljs
    jinja
    pug
    twig
    liquid
    latex
    typst
    rst
    mermaid
    org
    djot
    dot
    bibtex
    json
    yaml
    toml
    sql
    properties
    csv
    diff
    hcl
    json5
    nginx
    rego
    starlark
    kdl
    cue
    dhall
    jsonnet
    editorconfig
    gitcommit
    gitignore
    http
    hurl
    regex
    hjson
    nickel
    make
    just
    cmake
    meson
    dockerfile
    proto
    glsl
    wgsl
    hlsl
    verilog
    systemverilog
    vhdl
    query
    tcl
    awk
    fish
    cuda
    llvm
    asm
    promql
    mlir
    nasm
    smali
    blade
    embedded_template
    razor
    slim
    jq
    sparql
    prql
    bicep
    capnp
    thrift
    prisma
    pkl
    vala
    ninja
    git_config
    gitattributes
    git_rebase
    purescript
    idris
    c3
    smithy
    typespec
    hocon
    textproto
    ron
    ledger
    beancount
    elvish
    slint
    groq
    vrl
    ql
    gdshader
    ispc
    caddy
    gn
    vento
    hack
    hare
    inko
    pony
    roc
    wing
    fennel
    eex
    glimmer
    htmldjango
    gotmpl
    vimdoc
    rnoweb
    gomod
    gowork
    gosum
    puppet
    zsh
    kconfig
    circom
    arduino
    bitbake
    devicetree
    fidl
    idl
    janet_simple
    kcl
    linkerscript
    rbs
    slang
    sourcepawn
    squirrel
    sproto
    ssh_config
    systemtap
    tiger
    vhs
    xresources
    robots_txt
    desktop
    authzed
    bass
    brightscript
    cairo
    bpftrace
    cooklang
    corn
    faust
    firrtl
    gap
    gnuplot
    goctl
    godot_resource
    gren
    hyprlang
    kos
    liquidsoap
    nqc
    rasi
    requirements
    robot
    typoscript
    wgsl_bevy
    qmldir
    agda
    angular
    apex
    bp
    chatito
    comment
    cpon
    disassembly
    doxygen
    dtd
    earthfile
    ebnf
    eds
    elsa
    enforce
    facility
    foam
    forth
    fsh
    func
    gaptst
    glimmer_javascript
    glimmer_typescript
    gpg
    gstlaunch
    haskell_persistent
    heex
    helm
    hoon
    ini
    javadoc
    jinja_inline
    jjdescription
    kitty
    koto
    kusto
    lalrpop
    leo
    luadoc
    luap
    luau
    m68k
    markdown_inline
    menhir
    nim_format_string
    nu
    objdump
    ocaml_interface
    ocamllex
    passwd
    pem
    php_only
    phpdoc
    pioasm
    po
    poe_filter
    printf
    psv
    pymanifest
    ralph
    re2c
    readline
    rifleconf
    runescript
    scfg
    scheme
    sflog
    snakemake
    snl
    soql
    sosl
    strace
    styled
    supercollider
    superhtml
    surface
    sway
    sxhkdrc
    t32
    tablegen
    tact
    teal
    templ
    tera
    terraform
    tlaplus
    todotxt
    tsv
    tsx
    turtle
    udev
    ungrammar
    unison
    usd
    uxntal
    wit
    wxml
    xcompose
    yang
    yuck
    ziggy
    ziggy_schema
)

set(TS_GRAMMAR_DLLS "")
foreach(_g ${TS_GRAMMARS})
    set(_dir "${TS_GRAMMAR_ROOT}/tree-sitter-${_g}")
    if(NOT EXISTS "${_dir}/src/parser.c")
        message(FATAL_ERROR "缺少语法源码：${_dir}/src/parser.c")
    endif()

    set(_srcs "${_dir}/src/parser.c")
    if(EXISTS "${_dir}/src/scanner.c")
        list(APPEND _srcs "${_dir}/src/scanner.c")
    endif()

    add_library(ts_${_g} SHARED ${_srcs})
    # scanner.c 里 #include "tree_sitter/parser.h"，需要把语法自己的 src 目录加进来
    target_include_directories(ts_${_g} PRIVATE "${_dir}/src" "${TS_ROOT}/lib/include")
    if(MSVC)
        # 语法源码用到 _Static_assert 等 C11 特性，MSVC 默认按更早的方言编译 .c；
        # /utf-8 也必须有：部分 scanner.c 里带 Unicode 注释（如 haskell 的 ⟧ ⦈），
        # 按 GBK 读会把注释吃掉，报出莫名其妙的语法错误。
        target_compile_options(ts_${_g} PRIVATE /std:c11 /utf-8)
        # tree-sitter-just 的 scanner.c 用 assert() 做状态校验，源码里有
        #   #ifdef NDEBUG / #error "expected assertions to be enabled"
        # Release 的 /DNDEBUG 会直接编译失败。这里单独取消该宏，只影响这一个 dll。
        if(_g STREQUAL "just")
            target_compile_options(ts_${_g} PRIVATE /UNDEBUG)
        endif()
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        # Linux/macOS 下 Release 同样带 -DNDEBUG，just 的 scanner.c 会
        # 触发 #error "expected assertions to be enabled"。GCC/Clang 用 -UNDEBUG
        # 取消（等价于 MSVC 的 /UNDEBUG），只影响这一个语法 dll。
        if(_g STREQUAL "just")
            target_compile_options(ts_${_g} PRIVATE -UNDEBUG)
        endif()
    endif()
    set_target_properties(ts_${_g} PROPERTIES
        OUTPUT_NAME "ts-${_g}"
        PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/grammars"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/grammars")

    list(APPEND TS_GRAMMAR_DLLS ts_${_g})
endforeach()

# ---------------------------------------------------------------------------
# 源码清单（CONFIGURE_DEPENDS：新增 .h/.cpp 时自动重新 configure）
# ---------------------------------------------------------------------------
file(GLOB_RECURSE APP_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

set(APP_RC "${CMAKE_CURRENT_SOURCE_DIR}/src/CodeEditor2.rc")
if(WIN32 AND EXISTS "${APP_RC}")
    list(APPEND APP_SOURCES "${APP_RC}")
endif()

source_group("Header Files" FILES ${APP_HEADERS})
source_group("Source Files" FILES ${APP_SOURCES})
source_group("tree-sitter" FILES ${TS_LIB_SOURCES})

# ---------------------------------------------------------------------------
# 可执行文件
# ---------------------------------------------------------------------------
if(WIN32)
    set(APP_EXE_OPTION WIN32)
else()
    set(APP_EXE_OPTION "")
endif()
add_executable(CodeEditor2 ${APP_EXE_OPTION} ${APP_HEADERS} ${APP_SOURCES} ${TS_LIB_SOURCES})

target_include_directories(CodeEditor2 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${SOUI4_ROOT}/SOUI/include"
    "${SOUI4_ROOT}/utilities/include"
    "${SOUI4_ROOT}/components"
    "${SOUI4_ROOT}/controls.extend"
    "${SOUI4_ROOT}/third-part/Scintilla/include"
    "${CMAKE_BINARY_DIR}/soui4/config"            # 由 soui4 生成的 config.h
    ${TS_INCLUDE_DIRS}
)
if(NOT WIN32)
    # soui4 顶层用 include_directories() 加的 swinx/include 只在其目录作用域生效，
    # 不会传播到本工程；不补上则 souistd.h 找不到 windows.h。
    target_include_directories(CodeEditor2 PRIVATE "${SOUI4_ROOT}/swinx/include")
endif()

# 语法 dll 要跟 exe 一起构建（但不链接）
add_dependencies(CodeEditor2 ${TS_GRAMMAR_DLLS})

# UNICODE/_UNICODE 与 soui4 的 SOUI_USE_UNICODE=ON 对齐。
# 不要在这里写 WCHAR_SIZE=2：Linux 下 wchar_t 是 4 字节 UTF-32。
target_compile_definitions(CodeEditor2 PRIVATE UNICODE _UNICODE)

if(MSVC)
    target_compile_options(CodeEditor2 PRIVATE /utf-8 /EHsc)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(CodeEditor2 PRIVATE -fpermissive)
endif()

# soui4：内核 dll；utilities4：工具库；ExtendCtrls：扩展控件（含 SScintillaView）
target_link_libraries(CodeEditor2 PRIVATE soui4 utilities4 ExtendCtrls Scintilla)

# 保证运行时需要的 dll 都被构建出来（它们与本 exe 输出到同一目录）
add_dependencies(CodeEditor2 soui4 ExtendCtrls soui-sys-resource translator)
foreach(_dep render-skia imgdecoder-stb)
    if(TARGET ${_dep})
        add_dependencies(CodeEditor2 ${_dep})
    endif()
endforeach()

# 高 DPI：不在这里用 /MANIFEST:EMBED 手动注入清单。
# Ninja 生成器会通过 CMake 的 vs_link_exe 包装器在链接后再跑一次 mt.exe，
# 若链接器已用 /MANIFEST:EMBED 直接嵌入，mt.exe 会因“无清单输入”而报 c10100a7。
# 交给 CMake 默认的清单处理即可；SOUI 自身负责 DPI 缩放。

# ---------------------------------------------------------------------------
# 系统资源：Windows 用 DLL，其他平台用 zip（入口代码里按平台选择加载方式）
# ---------------------------------------------------------------------------
if(WIN32)
    add_custom_command(TARGET CodeEditor2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:soui-sys-resource>
            $<TARGET_FILE_DIR:CodeEditor2>/
        COMMENT "copy soui-sys-resource.dll")
else()
    add_custom_command(TARGET CodeEditor2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SOUI4_ROOT}/soui-sys-resource.zip"
            $<TARGET_FILE_DIR:CodeEditor2>/
        COMMENT "copy soui-sys-resource.zip")
endif()

# ---------------------------------------------------------------------------
# 应用资源：uires 整目录同步（新增 XML 无需重新 configure）
# ---------------------------------------------------------------------------
set(_CODEEDITOR2_OUT_DIR "${CMAKE_BINARY_DIR}/bin")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/uires/uires.idx")
    add_custom_target(codeeditor2-uires ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/uires"
            "${_CODEEDITOR2_OUT_DIR}/uires"
        COMMENT "sync uires")
    add_dependencies(CodeEditor2 codeeditor2-uires)
endif()

set_target_properties(CodeEditor2 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${_CODEEDITOR2_OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${_CODEEDITOR2_OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${_CODEEDITOR2_OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${_CODEEDITOR2_OUT_DIR}"
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:CodeEditor2>"
    FOLDER "."
)
