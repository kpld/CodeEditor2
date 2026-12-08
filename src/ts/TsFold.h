#pragma once

#include <tree_sitter/api.h>

#include <vector>

/**
 * 由语法树计算每行的折叠信息。
 *
 * 规则：跨行、且类型属于「容器」的节点就是一处折叠 —— 起始行标记为折叠头，
 * 起始行之后到结束行的每一行层级 +1。同一行区间只算一次
 * （function_definition 和它的 compound_statement 往往完全重叠）。
 *
 * @param root        语法树根节点
 * @param nLineCount  文档总行数（输出数组按行数分配）
 * @param levels      输出：每行折叠层级（0 起）
 * @param headers     输出：每行是否为折叠头
 */
void TsComputeFolds(TSNode root, int nLineCount, std::vector<int> &levels,
                    std::vector<unsigned char> &headers);
