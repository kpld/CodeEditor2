#include "stdafx.h"
#include "TsHighlighter.h"

#include <algorithm>
#include <map>
#include <regex>
#include <set>
#include <stdio.h>
#include <string.h>

#include "LangDef.h" // ELangRole
#include "TsLanguages.h"

namespace
{
// ---------------------------------------------------------------------------
// 捕获名 -> 语义角色
//
// highlights.scm 里的捕获名是「点分层级」的（keyword.function、string.escape…），
// 这里先精确匹配，再取最长前缀匹配，于是新增语言时不需要再写映射表。
// ---------------------------------------------------------------------------
struct SRoleRule
{
    const char *pszName;
    int         nRole;
};

const SRoleRule g_roleRules[] = {
    {"comment.documentation", ROLE_COMMENTDOC},
    {"comment", ROLE_COMMENT},
    {"keyword.operator", ROLE_OPERATOR},
    {"keyword.control", ROLE_KEYWORD},
    {"keyword.function", ROLE_KEYWORD},
    {"keyword.return", ROLE_KEYWORD},
    {"keyword.type", ROLE_TYPE},
    {"keyword", ROLE_KEYWORD},
    {"string.escape", ROLE_CHAR},
    {"string.special", ROLE_CHAR},
    {"string.regexp", ROLE_STRING},
    {"string", ROLE_STRING},
    {"character", ROLE_CHAR},
    {"escape", ROLE_CHAR},
    {"number", ROLE_NUMBER},
    {"float", ROLE_NUMBER},
    {"boolean", ROLE_CONSTANT},
    {"constant.builtin", ROLE_CONSTANT},
    {"constant", ROLE_CONSTANT},
    {"type.builtin", ROLE_TYPE},
    {"type.qualifier", ROLE_TYPE},
    {"type", ROLE_TYPE},
    {"constructor", ROLE_TYPE},
    {"function.macro", ROLE_PREPROC},
    {"function.method", ROLE_FUNCTION},
    {"function", ROLE_FUNCTION},
    {"method", ROLE_FUNCTION},
    {"variable.parameter", ROLE_VARIABLE},
    {"variable.builtin", ROLE_CONSTANT},
    {"variable.member", ROLE_VARIABLE},
    {"variable", ROLE_VARIABLE},
    {"property", ROLE_VARIABLE},
    {"field", ROLE_VARIABLE},
    {"attribute", ROLE_ATTRIBUTE},
    {"tag.error", ROLE_ERROR},
    {"tag", ROLE_TAG},
    {"label", ROLE_TAG},
    {"namespace", ROLE_TYPE},
    {"module", ROLE_TYPE},
    {"operator", ROLE_OPERATOR},
    {"delimiter", ROLE_OPERATOR},
    {"punctuation.special", ROLE_OPERATOR},
    {"preproc", ROLE_PREPROC},
    {"include", ROLE_PREPROC},
    {"define", ROLE_PREPROC},
    {"directive", ROLE_PREPROC},
    {"markup.heading", ROLE_HEADING},
    {"markup.link", ROLE_LINK},
    {"markup.raw", ROLE_STRING},
    {"markup.bold", ROLE_KEYWORD},
    {"markup.italic", ROLE_KEYWORD},
    {"markup.list", ROLE_KEYWORD},
    {"markup.quote", ROLE_COMMENT},
    {"text.title", ROLE_HEADING},
    {"text.literal", ROLE_STRING},
    {"text.reference", ROLE_LINK},
    {"text.emphasis", ROLE_KEYWORD},
    {"error", ROLE_ERROR},
};

const int g_nRoleRuleCount = (int)(sizeof(g_roleRules) / sizeof(g_roleRules[0]));

int RoleForCapture(const char *pszName, uint32_t nLen)
{
    if (!pszName || nLen == 0)
        return -1;

    // 1) 精确匹配
    for (int i = 0; i < g_nRoleRuleCount; i++)
    {
        if (strlen(g_roleRules[i].pszName) == nLen &&
            strncmp(g_roleRules[i].pszName, pszName, nLen) == 0)
            return g_roleRules[i].nRole;
    }

    // 2) 最长前缀匹配（前缀后必须是 '.' 或字符串结束）
    int nBest = -1;
    int nBestLen = -1;
    for (int i = 0; i < g_nRoleRuleCount; i++)
    {
        size_t nRuleLen = strlen(g_roleRules[i].pszName);
        // nBestLen 初值是 -1，直接强转 size_t 会变成 SIZE_MAX，
        // 使这一条件恒真、所有规则被跳过 -> 前缀匹配永远失效
        // （表现为 @keyword.control.gren 这类三段式捕获名全不着色）。
        if (nRuleLen >= nLen || (nBestLen >= 0 && nRuleLen <= (size_t)nBestLen))
            continue;
        if (strncmp(g_roleRules[i].pszName, pszName, nRuleLen) != 0)
            continue;
        if (pszName[nRuleLen] != '.')
            continue;
        nBest = g_roleRules[i].nRole;
        nBestLen = (int)nRuleLen;
    }
    return nBest;
}

// ---------------------------------------------------------------------------
// 把 highlights.scm 切成顶层表达式
//
// 语法仓库里的查询可能与当前语法版本不完全同步（某个节点类型被改名/删除），
// 只要有一条模式编译失败，整份查询就会失败、该语言完全没有高亮。
// 所以这里按顶层表达式切分，逐条试编译，把编不过的那几条丢掉。
// ---------------------------------------------------------------------------
std::vector<std::string> SplitTopLevelForms(const char *pszSrc)
{
    std::vector<std::string> forms;
    std::string              cur;
    int                      nDepth = 0;
    bool                     bInString = false;
    bool                     bInComment = false;

    const char *p = pszSrc;
    while (*p)
    {
        const char c = *p;
        if (bInComment)
        {
            cur.push_back(c);
            if (c == '\n')
            {
                bInComment = false;
                if (nDepth == 0 && !cur.empty())
                {
                    forms.push_back(cur);
                    cur.clear();
                }
            }
            ++p;
            continue;
        }
        if (bInString)
        {
            cur.push_back(c);
            if (c == '\\' && p[1])
            {
                cur.push_back(p[1]);
                p += 2;
                continue;
            }
            if (c == '"')
                bInString = false;
            ++p;
            continue;
        }
        if (c == ';')
        {
            bInComment = true;
            cur.push_back(c);
            ++p;
            continue;
        }
        if (c == '"')
        {
            bInString = true;
            cur.push_back(c);
            ++p;
            continue;
        }
        if (c == '(' || c == '[')
            nDepth++;
        else if (c == ')' || c == ']')
            nDepth--;
        cur.push_back(c);
        ++p;
        if (c == '\n' && nDepth <= 0)
        {
            nDepth = 0;
            if (!cur.empty())
            {
                forms.push_back(cur);
                cur.clear();
            }
        }
    }
    if (!cur.empty())
        forms.push_back(cur);
    return forms;
}

bool TryCompileQuery(const TSLanguage *pLang, const std::string &src)
{
    uint32_t     nOffset = 0;
    TSQueryError eError = TSQueryErrorNone;
    TSQuery     *pQuery = ts_query_new(pLang, src.c_str(), (uint32_t)src.size(), &nOffset, &eError);
    if (!pQuery)
        return false;
    ts_query_delete(pQuery);
    return true;
}

// 编译高亮查询；整份失败时退化为「逐条编译、丢弃坏模式」。
// 返回 NULL 表示该语言无法高亮。
TSQuery *BuildQuery(const TSLanguage *pLang, const char *pszSource, int *pnSkipped)
{
    if (pnSkipped)
        *pnSkipped = 0;
    if (!pLang || !pszSource || !*pszSource)
        return NULL;

    uint32_t     nOffset = 0;
    TSQueryError eError = TSQueryErrorNone;
    const size_t nLen = strlen(pszSource);
    TSQuery     *pQuery = ts_query_new(pLang, pszSource, (uint32_t)nLen, &nOffset, &eError);
    if (pQuery)
        return pQuery;

    // 逐条筛选
    std::vector<std::string> forms = SplitTopLevelForms(pszSource);
    std::string              good;
    int                      nSkipped = 0;
    for (size_t i = 0; i < forms.size(); i++)
    {
        if (!TryCompileQuery(pLang, forms[i]))
        {
            nSkipped++;
            continue;
        }
        good += forms[i];
        good += "\n";
    }
    if (pnSkipped)
        *pnSkipped = nSkipped;
    if (good.empty())
        return NULL;

    nOffset = 0;
    eError = TSQueryErrorNone;
    return ts_query_new(pLang, good.c_str(), (uint32_t)good.size(), &nOffset, &eError);
}


// ---------------------------------------------------------------------------
// 递归遍历语法树，累积折叠层级
// ---------------------------------------------------------------------------
std::string NodeText(const std::string &text, TSNode node)
{
    const uint32_t nStart = ts_node_start_byte(node);
    const uint32_t nEnd = ts_node_end_byte(node);
    if (nStart >= text.size() || nEnd <= nStart)
        return std::string();
    if (nEnd > text.size())
        return text.substr(nStart);
    return text.substr(nStart, nEnd - nStart);
}

// 捕获名 -> 该匹配里对应的节点文本
bool ResolveArg(const std::string &arg, bool bCapture, const TSQuery *pQuery,
                const TSQueryMatch &match, const std::string &text, std::string &out)
{
    if (!bCapture)
    {
        out = arg;
        return true;
    }
    for (uint32_t i = 0; i < match.capture_count; i++)
    {
        uint32_t    nLen = 0;
        const char *pszName = ts_query_capture_name_for_id(pQuery, match.captures[i].index, &nLen);
        if (pszName && arg.size() == nLen && strncmp(arg.c_str(), pszName, nLen) == 0)
        {
            out = NodeText(text, match.captures[i].node);
            return true;
        }
    }
    return false;
}

// 正则缓存：同一份查询里同一个模式会被反复求值
bool RegexMatches(const std::string &strText, const std::string &strPattern)
{
    static std::map<std::string, std::regex> s_cache;
    std::map<std::string, std::regex>::iterator it = s_cache.find(strPattern);
    if (it == s_cache.end())
    {
        try
        {
            std::regex re(strPattern, std::regex::ECMAScript);
            it = s_cache.insert(std::make_pair(strPattern, re)).first;
        }
        catch (const std::regex_error &)
        {
            // tree-sitter 的正则语法与 ECMAScript 不完全一致（如内联 (?i)），
            // 编译失败时不做过滤，避免整条规则失效
            return true;
        }
    }
    try
    {
        return std::regex_search(strText, it->second);
    }
    catch (const std::regex_error &)
    {
        return true;
    }
}

bool EvalOnePredicate(const std::string &strName, const std::vector<std::string> &args,
                      const std::vector<bool> &isCapture, const TSQuery *pQuery,
                      const TSQueryMatch &match, const std::string &text)
{
    std::vector<std::string> values(args.size());
    for (size_t i = 0; i < args.size(); i++)
    {
        if (!ResolveArg(args[i], isCapture[i], pQuery, match, text, values[i]))
            return true; // 参数里的捕获不在本次匹配里，视为不影响
    }

    if (strName == "match?" || strName == "#match?")
        return values.size() >= 2 && RegexMatches(values[0], values[1]);
    if (strName == "not-match?" || strName == "#not-match?")
        return !(values.size() >= 2 && RegexMatches(values[0], values[1]));
    if (strName == "eq?" || strName == "#eq?")
        return values.size() >= 2 && values[0] == values[1];
    if (strName == "not-eq?" || strName == "#not-eq?")
        return !(values.size() >= 2 && values[0] == values[1]);
    if (strName == "any-of?" || strName == "#any-of?")
    {
        for (size_t i = 1; i < values.size(); i++)
        {
            if (values[0] == values[i])
                return true;
        }
        return false;
    }
    if (strName == "not-any-of?" || strName == "#not-any-of?")
    {
        for (size_t i = 1; i < values.size(); i++)
        {
            if (values[0] == values[i])
                return false;
        }
        return true;
    }
    return true; // 未支持的谓词不过滤
}

bool EvalPredicates(const TSQuery *pQuery, const TSQueryMatch &match, const std::string &text)
{
    uint32_t                      nSteps = 0;
    const TSQueryPredicateStep   *pSteps = ts_query_predicates_for_pattern(
        pQuery, match.pattern_index, &nSteps);
    if (!pSteps || nSteps == 0)
        return true;

    uint32_t i = 0;
    while (i < nSteps)
    {
        if (pSteps[i].type != TSQueryPredicateStepTypeString)
        {
            i++;
            continue;
        }
        uint32_t    nNameLen = 0;
        const char *pszName = ts_query_string_value_for_id(pQuery, pSteps[i].value_id, &nNameLen);
        const std::string strName(pszName ? pszName : "", nNameLen);
        i++;

        std::vector<std::string> args;
        std::vector<bool>        isCapture;
        while (i < nSteps && pSteps[i].type != TSQueryPredicateStepTypeDone)
        {
            uint32_t nLen = 0;
            if (pSteps[i].type == TSQueryPredicateStepTypeCapture)
            {
                const char *psz = ts_query_capture_name_for_id(pQuery, pSteps[i].value_id, &nLen);
                args.push_back(std::string(psz ? psz : "", nLen));
                isCapture.push_back(true);
            }
            else
            {
                const char *psz = ts_query_string_value_for_id(pQuery, pSteps[i].value_id, &nLen);
                args.push_back(std::string(psz ? psz : "", nLen));
                isCapture.push_back(false);
            }
            i++;
        }
        i++; // 跳过 Done

        if (!EvalOnePredicate(strName, args, isCapture, pQuery, match, text))
            return false;
    }
    return true;
}
} // namespace

// ===========================================================================
// 生命周期 / 语言
// ===========================================================================
CTsHighlighter::CTsHighlighter()
    : m_pLang(NULL)
    , m_pQuery(NULL)
    , m_pCursor(NULL)
    , m_pTree(NULL)
    , m_bTextValid(false)
    , m_bNeedParse(true)
    , m_bFoldsValid(false)
    , m_bWantFolds(true)
    , m_nFoldLineCount(0)
    , m_nFoldGeneration(0)
    , m_nLastParseMs(0)
    , m_nVersion(1)
{
    m_pCursor = ts_query_cursor_new();
    m_worker.Start();
}

CTsHighlighter::~CTsHighlighter()
{
    m_worker.Stop();
    ReleaseQuery();
    ReleaseTree();
    if (m_pCursor)
    {
        ts_query_cursor_delete(m_pCursor);
        m_pCursor = NULL;
    }
}

void CTsHighlighter::ReleaseQuery()
{
    if (m_pQuery)
    {
        ts_query_delete(m_pQuery);
        m_pQuery = NULL;
    }
}

void CTsHighlighter::ReleaseTree()
{
    if (m_pTree)
    {
        ts_tree_delete(m_pTree);
        m_pTree = NULL;
    }
}

bool CTsHighlighter::SetLanguage(const char *pszGrammar)
{
    m_strGrammar = pszGrammar ? pszGrammar : "";
    ReleaseQuery();
    ReleaseTree();
    m_strText.clear();
    m_editsSinceSubmit.clear();
    m_foldLevels.clear();
    m_foldHeaders.clear();
    m_bTextValid = false;
    m_bFoldsValid = false;
    m_bNeedParse = true;
    m_nFoldLineCount = 0;
    m_nVersion++;

    m_pLang = NULL;
    if (m_strGrammar.empty())
        return false;

    m_pLang = TsFindLanguage(m_strGrammar.c_str());
    if (!m_pLang)
    {
        OutputDebugStringA("[tree-sitter] 未注册的语法: ");
        OutputDebugStringA(m_strGrammar.c_str());
        OutputDebugStringA("\n");
        return false;
    }

    const char *pszQuery = TsFindQuery(m_strGrammar.c_str());
    if (pszQuery)
    {
        int nSkipped = 0;
        m_pQuery = BuildQuery(m_pLang, pszQuery, &nSkipped);
        if (!m_pQuery)
        {
            OutputDebugStringA("[tree-sitter] highlights.scm 无法编译: ");
            OutputDebugStringA(m_strGrammar.c_str());
            OutputDebugStringA("\n");
        }
        else if (nSkipped > 0)
        {
            char szBuf[256] = {0};
            sprintf(szBuf, "[tree-sitter] %s: 跳过 %d 条无法编译的高亮模式\n",
                    m_strGrammar.c_str(), nSkipped);
            OutputDebugStringA(szBuf);
        }
    }
    return true;
}

// ===========================================================================
// 文本副本 + 行首表（增量解析的前提）
// ===========================================================================
void CTsHighlighter::SetText(const std::string &utf8)
{
    m_strText = utf8;
    m_bTextValid = true;
    ReleaseTree();
    m_editsSinceSubmit.clear();
    m_bFoldsValid = false;
    m_nVersion++;
    m_bNeedParse = true;
}

// 从 ptStart 往后走 nLen 个字节（统计其中的换行）得到另一个端点。
// 只扫编辑到的那一小段文本，与文档总行数无关。
static TSPoint AdvancePoint(TSPoint ptStart, const char *pText, int nLen)
{
    TSPoint pt = ptStart;
    for (int i = 0; i < nLen; i++)
    {
        if (pText[i] == '\n')
        {
            pt.row++;
            pt.column = 0;
        }
        else
        {
            pt.column++;
        }
    }
    return pt;
}

void CTsHighlighter::OnTextInsert(int nPos, const char *pText, int nLen, TSPoint ptStart)
{
    if (!m_bTextValid || !pText || nLen <= 0)
        return;
    if (nPos < 0 || nPos > (int)m_strText.size())
    {
        m_bTextValid = false; // 副本错位：等整篇重建
        return;
    }

    m_strText.insert((size_t)nPos, pText, (size_t)nLen);
    const TSPoint ptNewEnd = AdvancePoint(ptStart, pText, nLen);

    TSInputEdit edit;
    edit.start_byte = (uint32_t)nPos;
    edit.old_end_byte = (uint32_t)nPos;
    edit.new_end_byte = (uint32_t)(nPos + nLen);
    edit.start_point = ptStart;
    edit.old_end_point = ptStart;
    edit.new_end_point = ptNewEnd;

    // 先同步到"着色用的树"：结构还是旧的，但位置正确，能立刻按新文本着色；
    // 真正的重解析交给工作线程。
    if (m_pTree)
        ts_tree_edit(m_pTree, &edit);
    m_editsSinceSubmit.push_back(edit);

    m_nVersion++;
    m_bNeedParse = true;
}

void CTsHighlighter::OnTextDelete(int nPos, int nLen, TSPoint ptStart)
{
    if (!m_bTextValid || nLen <= 0)
        return;
    if (nPos < 0 || nPos + nLen > (int)m_strText.size())
    {
        m_bTextValid = false;
        return;
    }

    // 被删掉的文本还在副本里，直接扫它得到旧终点
    const TSPoint ptOldEnd = AdvancePoint(ptStart, m_strText.data() + nPos, nLen);
    m_strText.erase((size_t)nPos, (size_t)nLen);

    TSInputEdit edit;
    edit.start_byte = (uint32_t)nPos;
    edit.old_end_byte = (uint32_t)(nPos + nLen);
    edit.new_end_byte = (uint32_t)nPos;
    edit.start_point = ptStart;
    edit.old_end_point = ptOldEnd;
    edit.new_end_point = ptStart;

    if (m_pTree)
        ts_tree_edit(m_pTree, &edit);
    m_editsSinceSubmit.push_back(edit);

    m_nVersion++;
    m_bNeedParse = true;
}

// ===========================================================================
// 后台解析调度
// ===========================================================================
void CTsHighlighter::RequestParse(int nDocLen)
{
    if (!IsActive() || !m_bNeedParse)
        return;
    if (!IsTextSynced(nDocLen))
        return; // 等调用方 SetText 重建副本
    // 背压：上一轮还没回来就不再提交，避免连续打字堆一堆任务
    if (m_worker.IsBusy() || m_worker.HasResult())
        return;

    STsParseJob job;
    job.text = m_strText;
    job.grammar = m_strGrammar;
    job.pBaseTree = m_pTree ? ts_tree_copy(m_pTree) : NULL;
    job.version = m_nVersion;
    job.bNeedFolds = m_bWantFolds;

    m_worker.Submit(job);
    m_bNeedParse = false;
    m_editsSinceSubmit.clear(); // 这些编辑已经体现在 m_pTree 副本里
}

bool CTsHighlighter::PollResult()
{
    STsParseResult res;
    if (!m_worker.TakeResult(res))
        return false;
    if (!res.pTree)
        return false;

    // 提交之后又发生的编辑（只应用到了旧树上），补到新树上
    for (size_t i = 0; i < m_editsSinceSubmit.size(); i++)
        ts_tree_edit(res.pTree, &m_editsSinceSubmit[i]);
    m_editsSinceSubmit.clear();

    ReleaseTree();
    m_pTree = res.pTree;

    m_foldLevels.swap(res.levels);
    m_foldHeaders.swap(res.headers);
    m_nFoldLineCount = res.nLineCount;
    m_nLastParseMs = res.nParseMs;
    m_nFoldGeneration++;
    // 折叠关闭时 worker 不产出 levels，这里保持"无折叠数据"的语义
    m_bFoldsValid = !m_foldLevels.empty();
    return true;
}

// ===========================================================================
// 样式：只算请求到的那一段
// ===========================================================================
void CTsHighlighter::CollectStylesRange(std::vector<SRun> &runs, int nStart, int nStop) const
{
    runs.clear();
    if (!m_pTree || !m_pQuery || !m_pCursor || nStop <= nStart)
        return;
    if (nStart < 0)
        nStart = 0;

    struct SCapture
    {
        int nStart;
        int nEnd;
        int nRole;
        int nPattern;
        int nIndex;
    };
    std::vector<SCapture> captures;

    // 把查询限制在这个字节区间里：大文件也只有可见区那几千字节参与匹配
    const uint32_t nQueryStart = (uint32_t)(nStart > 64 ? nStart - 64 : 0);
    ts_query_cursor_set_byte_range(m_pCursor, nQueryStart, (uint32_t)nStop);
    ts_query_cursor_exec(m_pCursor, m_pQuery, ts_tree_root_node(m_pTree));

    TSQueryMatch match;
    uint32_t     nCaptureIndex = 0;
    while (ts_query_cursor_next_capture(m_pCursor, &match, &nCaptureIndex))
    {
        if (nCaptureIndex >= match.capture_count)
            continue;
        const TSQueryCapture &cap = match.captures[nCaptureIndex];

        uint32_t    nNameLen = 0;
        const char *pszName = ts_query_capture_name_for_id(m_pQuery, cap.index, &nNameLen);
        const int   nRole = RoleForCapture(pszName, nNameLen);
        if (nRole <= 0)
            continue; // 未映射的捕获（如 @punctuation）保持默认色

        if (!EvalPredicates(m_pQuery, match, m_strText))
            continue;

        int nCapStart = (int)ts_node_start_byte(cap.node);
        int nCapEnd = (int)ts_node_end_byte(cap.node);
        if (nCapStart < nStart)
            nCapStart = nStart;
        if (nCapEnd > nStop)
            nCapEnd = nStop;
        if (nCapEnd <= nCapStart)
            continue;

        SCapture c = {nCapStart, nCapEnd, nRole, (int)match.pattern_index, (int)nCaptureIndex};
        captures.push_back(c);
    }

    if (captures.empty())
        return;

    std::sort(captures.begin(), captures.end(), [](const SCapture &a, const SCapture &b) {
        if (a.nStart != b.nStart)
            return a.nStart < b.nStart;
        if (a.nEnd != b.nEnd)
            return a.nEnd > b.nEnd;
        if (a.nPattern != b.nPattern)
            return a.nPattern < b.nPattern;
        return a.nIndex < b.nIndex;
    });

    const int                  nLen = nStop - nStart;
    std::vector<unsigned char> styles((size_t)nLen, (unsigned char)ROLE_DEFAULT);
    for (size_t i = 0; i < captures.size(); i++)
    {
        const SCapture &c = captures[i];
        memset(&styles[(size_t)(c.nStart - nStart)], c.nRole, (size_t)(c.nEnd - c.nStart));
    }

    int i = 0;
    while (i < nLen)
    {
        const unsigned char v = styles[(size_t)i];
        int j = i + 1;
        while (j < nLen && styles[(size_t)j] == v)
            j++;
        if (v != ROLE_DEFAULT)
        {
            SRun run = {nStart + i, j - i, (int)v};
            runs.push_back(run);
        }
        i = j;
    }
}
