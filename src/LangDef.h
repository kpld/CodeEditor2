#pragma once

#include <windows.h>

// ===========================================================================
// 语义角色
//
// tree-sitter 的高亮查询（highlights.scm）把语法节点捕获成带名字的捕获项
// （如 @keyword、@string、@function）。这里把这些捕获名归一到统一的语义角色，
// 角色号同时就是 Scintilla 的样式号（0..ROLE_COUNT-1），
// 于是「换配色」只需要换一张 角色 -> 颜色 的表，与语言无关。
// ===========================================================================
enum ELangRole
{
    ROLE_DEFAULT = 0,
    ROLE_COMMENT,      // 块注释 / 行注释
    ROLE_COMMENTDOC,   // 文档注释
    ROLE_KEYWORD,      // 关键字
    ROLE_KEYWORD2,     // 次级关键字 / 内建函数
    ROLE_TYPE,         // 类型
    ROLE_NUMBER,       // 数字
    ROLE_STRING,       // 字符串
    ROLE_CHAR,         // 字符 / 转义
    ROLE_OPERATOR,     // 运算符
    ROLE_PREPROC,      // 预处理指令
    ROLE_FUNCTION,     // 函数名 / 类名
    ROLE_VARIABLE,     // 变量 / 参数
    ROLE_CONSTANT,     // 常量 / 内建值
    ROLE_TAG,          // 标签
    ROLE_ATTRIBUTE,    // 属性
    ROLE_ENTITY,       // 实体
    ROLE_HEADING,      // 标题
    ROLE_LINK,         // 链接
    ROLE_ERROR,        // 错误（语法树中的 ERROR 节点）
    ROLE_ADDED,        // diff 新增行
    ROLE_REMOVED,      // diff 删除行
    ROLE_COUNT
};

// 每个角色是否需要加粗 / 斜体（与语言无关的通用约定）
inline bool RoleIsBold(int nRole)
{
    return nRole == ROLE_HEADING;
}

inline bool RoleIsItalic(int nRole)
{
    return false;   // 注释不再斜体
}

/**
 * @brief 一种「语言」的定义。
 *
 * 高亮不再依赖 Scintilla 自带的 lexer，而是由 pszGrammar 指定的 tree-sitter
 * 语法完成；pszGrammar 为 NULL 表示纯文本（不做语法高亮）。
 */
struct SLangDef
{
    const wchar_t* pszId;        // 语言标识，如 L"cpp"
    const wchar_t* pszName;      // 显示名，如 L"C++"
    const wchar_t* pszExts;      // 关联扩展名，分号分隔，如 L".cpp;.h"
    const wchar_t* pszFileNames; // 特殊文件名（小写、分号分隔），如 L"makefile"
    const char*    pszGrammar;   // tree-sitter 语法名，如 "cpp"；NULL = 纯文本
    const char*    pszLineComment; // 行注释符，NULL 表示不支持
    const char*    pszBlockStart;  // 块注释起始，NULL 表示不支持
    const char*    pszBlockEnd;
    bool           bAutoIndent;  // 换行后是否自动继承缩进
};

namespace Lang
{
// 语言表
int             GetCount();
const SLangDef* Get(int nIndex);
int             GetTextIndex();

// 查找：未匹配时返回纯文本语言的下标
int FindById(const wchar_t* pszId);
int FindByFileName(const wchar_t* pszFileName);
} // namespace Lang
