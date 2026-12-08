#pragma once

#include "stdafx.h"
#include <SScintillaView.h>

#include <string>

#include "LangDef.h"
#include "EncodingUtil.h" // ELineEnding / EFileEncoding
#include "ts/TsHighlighter.h"

struct SCNotification;
class CCodeEditorCtrl;

// 编辑器向宿主窗口回调（状态栏刷新、标题栏修改标记、快捷键转发）
class IEditorHost
{
  public:
    virtual ~IEditorHost()
    {
    }
    virtual void OnEditorUpdateUI(CCodeEditorCtrl *pEditor) = 0;
    virtual void OnEditorModified(CCodeEditorCtrl *pEditor) = 0;
    virtual void OnEditorShortcut(CCodeEditorCtrl *pEditor, int nCmdId) = 0;
};

/**
 * @class CCodeEditorCtrl
 * @brief 基于 SScintillaView（无 HWND 的 Scintilla 引擎）的代码编辑控件。
 *
 * 在 SScintillaView 之上补充了：语言/配色配置、行号栏宽度自适应、
 * 查找替换、行编辑、注释切换等编辑器级操作。
 */
class CCodeEditorCtrl : public SScintillaView
{
    DEF_SOBJECT(SScintillaView, L"codeeditor")
  public:
    /**
     * 折叠功能总开关。
     *
     * 暂时关闭：大文件（8 MB / 38 万行）上「全部折叠」要 8 秒 ——
     * 那是 Scintilla 的 SCI_FOLDALL 逐个收缩折叠点造成的（O(n·嵌套深度)），
     * 不是高亮逻辑的问题，但体验上不能接受，所以先把入口和计算都关掉。
     *
     * 恢复方法：
     *   1) 这里改成 true；
     *   2) 把 uires/smenu/menu_view.xml 里的折叠菜单项加回来
     *      （1301 后面一行「显示折叠栏」，以及 1313/1314/1315 三项）；
     *   3) 重新编译。
     */
    static const bool kFoldingEnabled = false;
    CCodeEditorCtrl();
    virtual ~CCodeEditorCtrl();

    void SetHost(IEditorHost *pHost)
    {
        m_pHost = pHost;
    }

    // ---- 语言 / 配色 ----
    void ApplyLanguage(int nLang);
    int  GetLanguage() const
    {
        return m_nLang;
    }
    void ApplyTheme(int nTheme);
    int  GetTheme() const
    {
        return m_nTheme;
    }

    // ---- 文本 ----
    void        SetTextUtf8(const std::string &utf8);
    std::string GetTextUtf8();
    std::string GetSelectionUtf8();

    // ---- 视图选项 ----
    void SetShowLineNumber(bool bShow);
    bool IsShowLineNumber() const
    {
        return m_bLineNumber;
    }
    void SetWordWrap(bool bWrap);
    bool IsWordWrap() const
    {
        return m_bWordWrap;
    }
    void SetShowWhitespace(bool bShow);
    bool IsShowWhitespace() const
    {
        return m_bShowWhitespace;
    }
    void SetShowIndentGuides(bool bShow);
    bool IsShowIndentGuides() const
    {
        return m_bShowIndentGuides;
    }
    void SetHighlightCaretLine(bool bShow);
    bool IsHighlightCaretLine() const
    {
        return m_bCaretLine;
    }
    void ZoomIn();
    void ZoomOut();
    void ZoomReset();
    int  GetZoom();

    // ---- 代码折叠 ----
    void SetFoldingEnabled(bool bEnable);
    bool IsFoldingEnabled() const
    {
        return m_bFolding;
    }
    void FoldAll();          // 全部折叠
    void UnfoldAll();        // 全部展开
    void ToggleFoldAtCaret(); // 折叠/展开光标所在块

    // ---- 语法高亮（tree-sitter）----
    void RefreshHighlight();      // 重建文本副本并重新排队解析
    bool IsTsActive() const       // 当前语言是否有可用的 tree-sitter 语法
    {
        return m_ts.IsActive();
    }
    const char *GetTsGrammar() const
    {
        return m_ts.GetGrammar();
    }

    // ---- 状态 ----
    bool IsModified();
    void MarkSavePoint();
    int  GetLineCount();
    int  GetCurrentLine();   // 从 1 开始
    int  GetCurrentColumn(); // 从 1 开始
    int  GetSelectionLength();
    int  GetTextLength();
    bool IsOvertype();
    void SetOvertype(bool bOvertype);
    void SetEolMode(ELineEnding eol);

    // ---- 查找替换 ----
    struct SSearchOptions
    {
        bool bMatchCase;
        bool bWholeWord;
        bool bRegex;
        bool bForward;
        bool bWrap;
        SSearchOptions()
            : bMatchCase(false)
            , bWholeWord(false)
            , bRegex(false)
            , bForward(true)
            , bWrap(true)
        {
        }
    };
    bool FindNext(const std::wstring &strFind, const SSearchOptions &opt);
    bool ReplaceCurrent(const std::wstring &strFind, const std::wstring &strReplace,
                        const SSearchOptions &opt);
    int  ReplaceAll(const std::wstring &strFind, const std::wstring &strReplace,
                    const SSearchOptions &opt);
    int  MarkAll(const std::wstring &strFind, const SSearchOptions &opt);
    void ClearMarks();
    void GotoLine(int nLine);

    // ---- 行 / 块编辑 ----
    void DuplicateLine();
    void DeleteCurrentLine();
    void MoveLineUp();
    void MoveLineDown();
    void ToggleLineComment();
    void ToggleBlockComment();
    void TransformSelection(bool bUpper);
    void IndentSelection(bool bIndent);
    void TrimTrailingWhitespace();
    void SelectAllText();

    // ---- 快捷键（返回 true 表示已处理）----
    bool HandleShortcut(UINT nChar);

  protected:
    void OnScintillaNotify(const SCNotification &scn) OVERRIDE;
    void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);

    // ---- 浮层滚动条（Win11 风格：静止细条 / 悬停加宽显箭头 / 不占布局）----
    // 在 SScintillaView 的绘制之后叠加自绘滚动条；鼠标命中滚动条时优先消费，
    // 其余情况原样转给基类（交给 Scintilla 引擎处理）。
    void OnPaintEx(IRenderTarget *pRT);
    void OnMouseMoveEx(UINT nFlags, CPoint pt);
    void OnLButtonDownEx(UINT nFlags, CPoint pt);
    void OnLButtonUpEx(UINT nFlags, CPoint pt);
    void OnMouseLeaveEx();
    BOOL OnSetCursor(const CPoint &pt) OVERRIDE;

    bool  SbNeedV();
    bool  SbNeedH();
    bool  SbHoverActive() const;
    int   SbThick(bool bVert) const;
    CRect SbTrack(bool bVert) const;
    CRect SbThumbTrack(bool bVert) const; // 滑块可移动区间（悬停时扣掉两端箭头）
    CRect SbThumb(bool bVert);
    void  DrawOverlayScroll(IRenderTarget *pRT);
    void  UpdateSbHover(CPoint ptLocal);
    bool  SbHandleDown(CPoint ptLocal);
    void  SbUpdateDrag(CPoint ptLocal);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaintEx)
        MSG_WM_MOUSEMOVE(OnMouseMoveEx)
        MSG_WM_LBUTTONDOWN(OnLButtonDownEx)
        MSG_WM_LBUTTONUP(OnLButtonUpEx)
        MSG_WM_MOUSELEAVE(OnMouseLeaveEx)
        MSG_WM_KEYDOWN(OnKeyDown)
        MSG_WM_TIMER_EX(OnTimer)
    SOUI_MSG_MAP_END()

    void OnTimer(char cTimerID);

    void        UpdateLineNumberMargin();
    void        ApplyFoldSettings();
    void        UpdateFoldMarginWidth();
    void        ApplyAllStyles();
    void        OnDocTextModified(const SCNotification &scn); // 同步编辑到 tree-sitter
    void        EnsureStyled(int nTargetPos); // 给 [endStyled, nTargetPos] 这段着色
    void        RestyleVisible();             // 丢弃当前可见区的样式，等引擎重新请求
    void        PollParse();                  // 取后台解析结果并刷新
    void        StartPollTimer();
    void        StopPollTimer();
    void        ApplyTreeFolds();             // 把折叠层级同步给 Scintilla（只发变化的行）
    void        ApplySearchFlags(const SSearchOptions &opt);
    int         SearchInRange(int nStart, int nEnd, const std::string &strFind);
    void        DoAutoIndent();
    std::string GetRangeText(int nFrom, int nTo);

  private:
    IEditorHost *m_pHost;
    int          m_nLang;
    int          m_nTheme;
    bool         m_bLineNumber;
    bool         m_bWordWrap;
    bool         m_bShowWhitespace;
    bool         m_bShowIndentGuides;
    bool         m_bCaretLine;
    bool         m_bFolding;      // 是否显示折叠栏
    bool         m_bInAutoIndent; // 防止自动缩进递归
    bool         m_bInStyling;    // 防止样式下发过程中递归
    bool         m_bPollTimer;    // 解析轮询定时器是否已启动
    int          m_nLastLineCount;
    bool         m_bLastModified;
    DWORD        m_dwLastFoldApply; // 上次全量下发折叠层级的时刻（节流用）
    uint64_t     m_nFoldGen;        // 已下发的折叠数据版本

    // 上次下发给 Scintilla 的折叠层级（-1 = 未知），用于只更新变化的行
    std::vector<int>           m_foldApplied;
    CTsHighlighter m_ts;

    // 浮层滚动条状态
    bool m_bSbHoverV = false;
    bool m_bSbHoverH = false;
    bool m_bSbDragV = false;
    bool m_bSbDragH = false;
    int  m_nSbGrabV = 0;
    int  m_nSbGrabH = 0;
};
