#include "stdafx.h"
#include "TsFold.h"

#include <algorithm>
#include <string.h>

// ===========================================================================
// 可折叠节点类型
//
// 折叠点由语法树给出：一个「跨行」的容器节点（函数体、类体、if 块、对象字面量…）
// 就是一处折叠。这里列的是各语言里视觉上值得折叠的容器类型；
// 另外加了两条通用启发式（*_body / 含 block），覆盖没列到的语言。
// ===========================================================================
namespace
{
const char *const kFoldableRaw[] = {
    // C / C++
    "compound_statement", "field_declaration_list", "enumerator_list", "initializer_list",
    "class_specifier", "struct_specifier", "union_specifier", "enum_specifier",
    "namespace_definition", "function_definition", "lambda_expression", "declaration_list",
    "linkage_specification", "preproc_if", "preproc_ifdef", "preproc_else", "preproc_elif",
    "preproc_def", "comment",
    // Java
    "class_body", "constructor_body", "enum_body", "switch_block", "interface_body",
    "annotation_type_body", "array_initializer", "module_body", "class_declaration",
    "interface_declaration", "enum_declaration", "record_declaration", "block",
    "if_statement", "for_statement", "enhanced_for_statement", "while_statement",
    "do_statement", "switch_expression", "try_statement", "catch_clause",
    "synchronized_statement", "static_initializer",
    // JS / TS
    "statement_block", "object", "array", "object_pattern", "array_pattern",
    "function_declaration", "function_expression", "arrow_function", "method_definition",
    "jsx_element", "object_type",
    // Python
    "class_definition", "dictionary", "list", "set", "tuple", "decorated_definition",
    "match_statement", "case_clause", "with_statement", "except_clause",
    // Bash
    "subshell", "do_group", "case_statement", "case_item", "elif_clause", "else_clause",
    // CSS / HTML
    "rule_set", "media_statement", "keyframes_statement", "element", "script_element",
    "style_element",
    // Go
    "method_declaration", "struct_type", "interface_type", "composite_literal",
    "literal_value", "expression_switch_statement", "type_switch_statement",
    "select_statement", "expression_case", "type_case", "communication_case",
    "func_literal", "const_declaration", "var_declaration", "type_declaration",
    // Rust
    "struct_item", "enum_item", "impl_item", "trait_item", "mod_item", "function_item",
    "if_expression", "if_let_expression", "for_expression", "while_expression",
    "loop_expression", "match_expression", "match_block", "array_expression",
    "tuple_expression", "macro_definition", "token_tree", "enum_variant_list",
};

struct SFoldableTable
{
    std::vector<const char *> names;

    SFoldableTable()
    {
        const int n = (int)(sizeof(kFoldableRaw) / sizeof(kFoldableRaw[0]));
        names.assign(kFoldableRaw, kFoldableRaw + n);
        std::sort(names.begin(), names.end(),
                  [](const char *a, const char *b) { return strcmp(a, b) < 0; });
    }

    bool Has(const char *pszType) const
    {
        return std::binary_search(names.begin(), names.end(), pszType,
                                  [](const char *a, const char *b) { return strcmp(a, b) < 0; });
    }
};

const SFoldableTable &Foldable()
{
    static SFoldableTable s_table;
    return s_table;
}

bool EndsWith(const char *psz, const char *pszSuffix)
{
    size_t nLen = strlen(psz);
    size_t nSufLen = strlen(pszSuffix);
    return nLen >= nSufLen && strcmp(psz + nLen - nSufLen, pszSuffix) == 0;
}

bool IsFoldableType(const char *pszType)
{
    if (!pszType || !*pszType)
        return false;
    if (Foldable().Has(pszType))
        return true;
    // 通用启发式：类体/语句块之类的容器
    if (EndsWith(pszType, "_body") || EndsWith(pszType, "_block"))
        return true;
    if (strstr(pszType, "block") != NULL)
        return true;
    return false;
}

// ---------------------------------------------------------------------------
// 递归遍历语法树，累积折叠层级
//
// 两个关键剪枝（4 MB 文件有 70 万节点，不剪枝每次解析都要上百毫秒）：
//   1. 单行节点直接返回 —— 它的所有子孙也必然在单行内，不可能折叠；
//   2. 与父节点行区间完全相同的折叠不再重复计层
//      （function_definition 和它的 compound_statement 就是这样）。
// ---------------------------------------------------------------------------
void WalkFold(TSNode node, std::vector<int> &levels, std::vector<unsigned char> &headers,
              int nLineCount, int nParentStartRow, int nParentEndRow, int nDepth)
{
    if (nDepth > 256)
        return;

    const TSPoint ptStart = ts_node_start_point(node);
    const TSPoint ptEnd = ts_node_end_point(node);
    const int    nStartRow = (int)ptStart.row;
    int          nEndRow = (int)ptEnd.row;
    // 结束点正好落在下一行行首时（例如 preproc_def 把行尾换行也算进节点），
    // 视觉上最后一行内容其实在上一行，否则会多折一行空行
    if (ptEnd.column == 0 && nEndRow > nStartRow)
        nEndRow--;
    if (nEndRow >= nLineCount)
        nEndRow = nLineCount - 1;

    if (nStartRow >= nEndRow)
        return; // 单行节点：整棵子树都不可能跨行

    if (nStartRow >= 0 && nStartRow < nLineCount && IsFoldableType(ts_node_type(node)) &&
        !(nStartRow == nParentStartRow && nEndRow == nParentEndRow))
    {
        headers[(size_t)nStartRow] = 1;
        for (int r = nStartRow + 1; r <= nEndRow; r++)
            levels[(size_t)r]++;
    }

    const uint32_t nChildren = ts_node_named_child_count(node);
    for (uint32_t i = 0; i < nChildren; i++)
    {
        WalkFold(ts_node_named_child(node, i), levels, headers, nLineCount, nStartRow, nEndRow,
                 nDepth + 1);
    }
}

} // namespace

void TsComputeFolds(TSNode root, int nLineCount, std::vector<int> &levels,
                    std::vector<unsigned char> &headers)
{
    levels.assign((size_t)(nLineCount > 0 ? nLineCount : 0), 0);
    headers.assign((size_t)(nLineCount > 0 ? nLineCount : 0), 0);
    if (nLineCount <= 0)
        return;

    WalkFold(root, levels, headers, nLineCount, -1, -1, 0);
}
