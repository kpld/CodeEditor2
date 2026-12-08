#include "stdafx.h"
#include "TsParseWorker.h"

#include <chrono>

#include "TsFold.h"
#include "TsLanguages.h"

namespace
{
int CountLines(const std::string &text)
{
    int nLines = 1;
    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] == '\n')
            nLines++;
    }
    return nLines;
}
} // namespace

CTsParseWorker::CTsParseWorker()
    : m_bStop(false)
    , m_bBusy(false)
    , m_bHasJob(false)
    , m_bHasResult(false)
    , m_pParser(NULL)
    , m_pLang(NULL)
{
    m_job.pBaseTree = NULL;
    m_job.version = 0;
    m_job.bNeedFolds = true;
    m_result.pTree = NULL;
    m_result.version = 0;
    m_result.nLineCount = 0;
    m_result.nParseMs = 0;
}

CTsParseWorker::~CTsParseWorker()
{
    Stop();
}

void CTsParseWorker::Start()
{
    if (m_thread.joinable())
        return;
    m_bStop = false;
    m_thread = std::thread(&CTsParseWorker::ThreadMain, this);
}

void CTsParseWorker::Stop()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_bStop)
            return;
        m_bStop = true;
    }
    m_cv.notify_all();
    if (m_thread.joinable())
        m_thread.join();

    // 清掉残留的任务 / 结果
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        ReleaseJob(m_job);
        m_bHasJob = false;
        ReleaseResult(m_result);
        m_bHasResult = false;
    }
    if (m_pParser)
    {
        ts_parser_delete(m_pParser);
        m_pParser = NULL;
    }
    m_pLang = NULL;
    m_strGrammar.clear();
}

void CTsParseWorker::ReleaseJob(STsParseJob &job)
{
    if (job.pBaseTree)
    {
        ts_tree_delete(job.pBaseTree);
        job.pBaseTree = NULL;
    }
    job.text.clear();
}

void CTsParseWorker::ReleaseResult(STsParseResult &res)
{
    if (res.pTree)
    {
        ts_tree_delete(res.pTree);
        res.pTree = NULL;
    }
    res.levels.clear();
    res.headers.clear();
    res.nLineCount = 0;
    res.nParseMs = 0;
}

void CTsParseWorker::Submit(const STsParseJob &job)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        // 覆盖式：丢掉还没开始执行的旧任务（它的 baseTree 由这里负责释放）
        ReleaseJob(m_job);
        m_job = job;
        m_bHasJob = true;
    }
    m_cv.notify_one();
}

bool CTsParseWorker::TakeResult(STsParseResult &out)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_bHasResult)
        return false;
    out = m_result;
    m_result.pTree = NULL;
    m_result.levels.clear();
    m_result.headers.clear();
    m_bHasResult = false;
    return true;
}

bool CTsParseWorker::IsBusy() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bBusy || m_bHasJob;
}

bool CTsParseWorker::HasResult() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bHasResult;
}

void CTsParseWorker::EnsureLanguage(const std::string &grammar)
{
    if (grammar == m_strGrammar && m_pParser)
        return;

    m_strGrammar = grammar;
    m_pLang = NULL;
    if (m_pParser)
    {
        ts_parser_delete(m_pParser);
        m_pParser = NULL;
    }
    if (grammar.empty())
        return;

    const TSLanguage *pLang = TsFindLanguage(grammar.c_str());
    if (!pLang)
        return;
    m_pParser = ts_parser_new();
    if (!m_pParser)
        return;
    if (!ts_parser_set_language(m_pParser, pLang))
    {
        // ABI 不匹配：语法生成时的 LANGUAGE_VERSION 高于运行库支持的上限
        ts_parser_delete(m_pParser);
        m_pParser = NULL;
        return;
    }
    m_pLang = pLang;
}

void CTsParseWorker::RunJob(STsParseJob &job, STsParseResult &out)
{
    out.pTree = NULL;
    out.version = job.version;
    out.nLineCount = 0;
    out.nParseMs = 0;

    EnsureLanguage(job.grammar);
    if (!m_pParser || !m_pLang)
    {
        if (job.pBaseTree)
        {
            ts_tree_delete(job.pBaseTree);
            job.pBaseTree = NULL;
        }
        return;
    }

    const int nLineCount = CountLines(job.text);

    const std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    TSTree *pNew = ts_parser_parse_string(m_pParser, job.pBaseTree, job.text.c_str(),
                                          (uint32_t)job.text.size());
    const std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();

    // parse 内部会接管旧树？不会：tree-sitter 只读取旧树，调用方仍需释放
    if (job.pBaseTree)
    {
        ts_tree_delete(job.pBaseTree);
        job.pBaseTree = NULL;
    }

    out.nParseMs =
        (int)std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    out.nLineCount = nLineCount;

    if (!pNew)
        return;

    out.pTree = pNew;
    // 折叠关闭时不遍历语法树（大文件上这趟遍历要几毫秒，纯属白烧 CPU）
    if (job.bNeedFolds)
        TsComputeFolds(ts_tree_root_node(pNew), nLineCount, out.levels, out.headers);
}

void CTsParseWorker::ThreadMain()
{
    for (;;)
    {
        STsParseJob job;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this] { return m_bStop || m_bHasJob; });
            if (m_bStop)
                return;
            job = m_job;
            m_job.pBaseTree = NULL;
            m_job.text.clear();
            m_bHasJob = false;
            m_bBusy = true;
        }

        STsParseResult result;
        RunJob(job, result);
        ReleaseJob(job);

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_bBusy = false;
            if (m_bStop)
            {
                ReleaseResult(result);
                return;
            }
            // 结果槽只保留最新一份（正常情况下 UI 会及时取走）
            ReleaseResult(m_result);
            m_result = result;
            m_bHasResult = true;
        }
    }
}
