#pragma once

#include <tree_sitter/api.h>

#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/**
 * @brief 后台解析任务。
 *
 * 文本快照由 UI 线程拷贝一份传进来（UI 侧的文本副本会继续被编辑），
 * pBaseTree 是引用计数 +1 的旧树副本（UI 侧已经对它做过 ts_tree_edit，
 * 位置与文本快照一致），worker 负责 delete。
 */
struct STsParseJob
{
    std::string text;      // 全文快照（UTF-8）
    std::string grammar;   // tree-sitter 语法名，空 = 纯文本
    TSTree     *pBaseTree; // 增量解析的起点，可为 NULL
    uint64_t    version;
    bool        bNeedFolds; // 是否需要顺带算折叠（折叠关闭时省掉整棵树遍历）
};

/**
 * @brief 后台解析结果。
 *
 * pTree 的所有权交给 UI 线程（UI 用完自行 ts_tree_delete）。
 * levels / headers 是按行索引的折叠信息，由同一棵语法树算出，
 * 这样 UI 线程拿到结果后既不用再遍历树、也不用等第二次回调。
 */
struct STsParseResult
{
    TSTree                    *pTree;
    uint64_t                   version;
    std::vector<int>           levels;
    std::vector<unsigned char> headers;
    int                        nLineCount;
    int                        nParseMs;
};

/**
 * @class CTsParseWorker
 * @brief 独立的解析线程：把「整篇/增量解析 + 折叠计算」挪出 UI 线程。
 *
 * 为什么要独立线程：tree-sitter 解析 4 MB 的 C++ 约 600 ms（实测），
 * 放在 UI 线程里每次按键都会卡死界面。解析结果通过轮询取回
 * （UI 侧用一个短周期定时器 PollResult），不做跨线程消息。
 *
 * 线程模型：
 *   - UI 线程：Submit() 提交任务、TakeResult() 取结果，两者都很快（不阻塞解析）。
 *   - 工作线程：只有它碰 TSParser；任务采用「覆盖式」——新的提交会丢弃还没开始的旧任务，
 *     天然形成背压（UI 连续打字时不会堆一堆任务）。
 */
class CTsParseWorker
{
  public:
    CTsParseWorker();
    ~CTsParseWorker();

    void Start();
    void Stop();

    // 提交任务（覆盖尚未开始的旧任务）
    void Submit(const STsParseJob &job);

    // 取结果；没有结果返回 false
    bool TakeResult(STsParseResult &out);

    bool IsBusy() const;
    bool HasResult() const;

  private:
    void ThreadMain();
    void RunJob(STsParseJob &job, STsParseResult &out);
    void EnsureLanguage(const std::string &grammar);

    static void ReleaseJob(STsParseJob &job);
    static void ReleaseResult(STsParseResult &res);

    mutable std::mutex      m_mutex;
    std::condition_variable m_cv;
    std::thread             m_thread;

    bool        m_bStop;
    bool        m_bBusy;     // 正在解析
    bool        m_bHasJob;   // 有未开始的任务
    STsParseJob m_job;

    bool           m_bHasResult;
    STsParseResult m_result;

    // 以下只在线程内使用
    TSParser         *m_pParser;
    const TSLanguage *m_pLang;
    std::string       m_strGrammar;
};
