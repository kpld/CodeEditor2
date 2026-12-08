#pragma once

#include <tree_sitter/api.h>

#include <cstdint>
#include <string>
#include <vector>

#include "TsParseWorker.h"

/**
 * @class CTsHighlighter
 * @brief tree-sitter 高亮门面（UI 线程侧）。
 *
 * 分工：
 *   - 本类（UI 线程）：维护文本副本、同步编辑、按**可见区间**算样式、缓存折叠信息；
 *   - CTsParseWorker（工作线程）：整篇/增量解析 + 折叠计算。
 *
 * 为什么这么分：解析 4 MB 的 C++ 要 600 ms 量级，放 UI 线程会卡死输入；
 * 而着色只需要当前可见的那几屏，几千字节的查询匹配是微秒级，留在 UI 线程反而更简单
 * （不用来回跨线程搬样式）。
 *
 * 增量解析：每次编辑都同步到 UI 侧的树上（ts_tree_edit），提交任务时把树的
 * 引用计数副本交给工作线程，于是工作线程只需重解析变化的那一小段。
 */
class CTsHighlighter
{
  public:
    // 一段连续同角色的字节区间
    struct SRun
    {
        int nStart;
        int nLength;
        int nRole;
    };

    CTsHighlighter();
    ~CTsHighlighter();

    // ---- 语言 ----
    bool SetLanguage(const char *pszGrammar); // NULL / 未知 = 纯文本
    const char *GetGrammar() const
    {
        return m_strGrammar.c_str();
    }
    bool IsActive() const
    {
        return m_pLang != NULL;
    }

    // ---- 文本同步（UI 线程）----
    void SetText(const std::string &utf8); // 整篇替换（打开文件 / 编码转换等）
    // ptStart 由调用方从编辑器查（行/列），这里只按插入/删除的文本推算另一端，
    // 这样就不必维护「每行起始偏移」数组（20 万行时每次按键遍历一遍太贵）
    void OnTextInsert(int nPos, const char *pText, int nLen, TSPoint ptStart);
    void OnTextDelete(int nPos, int nLen, TSPoint ptStart);
    // 是否已经建立了文本副本（纯文本 / 刚切语言时为 false）
    bool HasTextCopy() const
    {
        return m_bTextValid;
    }
    // 副本长度与文档长度是否一致（不一致说明漏了编辑通知，需要整篇重建）
    bool IsTextSynced(int nDocLen) const
    {
        return m_bTextValid && (int)m_strText.size() == nDocLen;
    }

    // ---- 后台解析调度 ----
    void RequestParse(int nDocLen); // 内部按背压提交（工作线程忙时不重复提交）
    bool PollResult();              // 取回解析结果，返回 true 表示树/折叠已更新
    bool IsParsePending() const
    {
        return m_bNeedParse;
    }
    bool IsBusy() const
    {
        return m_worker.IsBusy();
    }
    int GetLastParseMs() const
    {
        return m_nLastParseMs;
    }

    // ---- 样式：只算 [nStart, nStop) 这一段 ----
    void CollectStylesRange(std::vector<SRun> &runs, int nStart, int nStop) const;

    // ---- 折叠 ----
    // 关闭后工作线程不再遍历语法树算折叠（编辑器在折叠功能下线时调用）
    void EnableFolds(bool bEnable)
    {
        m_bWantFolds = bEnable;
    }
    bool HasFolds() const
    {
        return m_bFoldsValid;
    }
    // 折叠数据的版本号：没变就不用重新下发（省掉几十万次比较）
    uint64_t GetFoldGeneration() const
    {
        return m_nFoldGeneration;
    }
    // 直接返回缓存引用（大文件有 20 万行，拷贝数组太贵）
    const std::vector<int> &GetFoldLevels() const
    {
        return m_foldLevels;
    }
    const std::vector<unsigned char> &GetFoldHeaders() const
    {
        return m_foldHeaders;
    }

  private:
    void ReleaseQuery();
    void ReleaseTree();

    const TSLanguage      *m_pLang;
    TSQuery               *m_pQuery;
    mutable TSQueryCursor *m_pCursor;
    TSTree                *m_pTree; // 着色用树（位置已随编辑同步）
    std::string            m_strGrammar;
    std::string              m_strText;  // 文本副本
    std::vector<TSInputEdit> m_editsSinceSubmit; // 提交后新增的编辑，取结果时补到新树
    std::vector<int>           m_foldLevels;
    std::vector<unsigned char> m_foldHeaders;
    bool                       m_bTextValid;
    bool                       m_bNeedParse;
    bool                       m_bFoldsValid;
    bool                       m_bWantFolds;
    int                        m_nFoldLineCount;
    uint64_t                   m_nFoldGeneration;
    int                        m_nLastParseMs;
    uint64_t                   m_nVersion;
    CTsParseWorker             m_worker;
};
