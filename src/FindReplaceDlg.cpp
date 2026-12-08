#include "stdafx.h"
#include "FindReplaceDlg.h"

#include "I18n.h"
#include "MainWnd.h"
#include "Theme.h"
#include "ids.h"

namespace
{
SStringW FindClr(COLORREF cr)
{
    SStringW s;
    s.Format(L"#%02X%02X%02X", GetRValue(cr), GetGValue(cr), GetBValue(cr));
    return s;
}

void FindSetTextColor(SWindow *p, const SStringW &cr)
{
    if (p)
        p->SetAttribute(L"colorText", cr);
}
} // namespace

CFindReplaceDlg::CFindReplaceDlg(CMainWnd *pOwner, bool bReplaceMode)
    : SHostDialog(_T("layout:dlg_find"))
    , m_pOwner(pOwner)
    , m_bReplaceMode(bReplaceMode)
    , m_bCase(false)
    , m_bWhole(false)
    , m_bRegex(false)
{
}

CFindReplaceDlg::~CFindReplaceDlg()
{
}

void CFindReplaceDlg::ApplyTheme(int nTheme)
{
    const STheme &th = Theme::Get(nTheme);
    const bool bDark = th.bDark;
    const SStringW strWindow = FindClr(th.chrome.crWindow);
    const SStringW strContent = FindClr(th.chrome.crContent);
    const SStringW strBorder = FindClr(th.chrome.crBorder);
    const SStringW strText = FindClr(th.chrome.crText);
    const SStringW strDim = FindClr(th.chrome.crTextDim);
    const SStringW strEditSkin = bDark ? SStringW(L"skin_edit_dark") : SStringW(L"skin_edit");
    const SStringW strBtnSkin = bDark ? SStringW(L"skin_find_btn_dark") : SStringW(L"skin_find_btn");

    if (SWindow *p = GetRoot())
    {
        p->SetAttribute(L"colorBkgnd", strContent);
        p->SetAttribute(L"colorBorder", strBorder);
    }
    if (SWindow *p = FindChildByName(L"caption"))
        p->SetAttribute(L"colorBkgnd", strWindow);

    FindSetTextColor(FindChildByName(L"txt_dlg_title"), strText);
    FindSetTextColor(FindChildByName(L"txt_find_label"), strText);
    FindSetTextColor(FindChildByName(L"txt_replace_label"), strText);
    FindSetTextColor(FindChildByName(L"edit_find"), strText);
    FindSetTextColor(FindChildByName(L"edit_replace"), strText);

    const wchar_t *arrChecks[] = {L"chk_case", L"chk_whole", L"chk_regex"};
    for (int i = 0; i < (int)(sizeof(arrChecks) / sizeof(arrChecks[0])); i++)
        FindSetTextColor(FindChildByName(arrChecks[i]), strText);

    if (SWindow *p = FindChildByName(L"wrap_find"))
        p->SetAttribute(L"skin", strEditSkin);
    if (SWindow *p = FindChildByName(L"wrap_replace"))
        p->SetAttribute(L"skin", strEditSkin);

    const wchar_t *arrButtons[] = {L"btn_find_next", L"btn_find_prev", L"btn_replace",
                                   L"btn_replace_all", L"btn_find_close"};
    for (int i = 0; i < (int)(sizeof(arrButtons) / sizeof(arrButtons[0])); i++)
    {
        if (SWindow *p = FindChildByName(arrButtons[i]))
        {
            p->SetAttribute(L"skin", strBtnSkin);
            p->SetAttribute(L"colorText", strText);
        }
    }
    // 次要文字（如提示）统一用 dim；当前布局没有独立提示控件，留作扩展。
    (void)strDim;
    if (SWindow *p = GetRoot())
        p->Invalidate();
}

void CFindReplaceDlg::SetParams(const std::wstring &strFind, const std::wstring &strReplace,
                                bool bCase, bool bWhole, bool bRegex)
{
    m_strFind = strFind;
    m_strReplace = strReplace;
    m_bCase = bCase;
    m_bWhole = bWhole;
    m_bRegex = bRegex;
}

std::wstring CFindReplaceDlg::GetFindText()
{
    SWindow *pEdit = FindChildByName(L"edit_find");
    if (!pEdit)
        return m_strFind;
    return std::wstring(pEdit->GetWindowText().c_str());
}

std::wstring CFindReplaceDlg::GetReplaceText()
{
    SWindow *pEdit = FindChildByName(L"edit_replace");
    if (!pEdit)
        return m_strReplace;
    return std::wstring(pEdit->GetWindowText().c_str());
}

bool CFindReplaceDlg::IsMatchCase()
{
    SWindow *pChk = FindChildByName(L"chk_case");
    return pChk && pChk->IsChecked();
}

bool CFindReplaceDlg::IsWholeWord()
{
    SWindow *pChk = FindChildByName(L"chk_whole");
    return pChk && pChk->IsChecked();
}

bool CFindReplaceDlg::IsRegex()
{
    SWindow *pChk = FindChildByName(L"chk_regex");
    return pChk && pChk->IsChecked();
}

BOOL CFindReplaceDlg::OnInitDialog(HWND /*wndFocus*/, LPARAM /*lInitParam*/)
{
    ApplyTheme(m_pOwner ? m_pOwner->GetTheme() : Theme::LIGHT);

    // 标题
    SWindow *pTitle = FindChildByName(L"txt_dlg_title");
    if (pTitle)
        pTitle->SetWindowText(I18n::T(m_bReplaceMode ? L"替换" : L"查找"));

    // 查找/替换内容
    SWindow *pFind = FindChildByName(L"edit_find");
    if (pFind)
        pFind->SetWindowText(m_strFind.c_str());
    SWindow *pReplace = FindChildByName(L"edit_replace");
    if (pReplace)
        pReplace->SetWindowText(m_strReplace.c_str());

    // 选项
    SWindow *pChk = FindChildByName(L"chk_case");
    if (pChk)
        pChk->SetCheck(m_bCase);
    pChk = FindChildByName(L"chk_whole");
    if (pChk)
        pChk->SetCheck(m_bWhole);
    pChk = FindChildByName(L"chk_regex");
    if (pChk)
        pChk->SetCheck(m_bRegex);

    // 查找模式下隐藏替换相关内容。
    // 注意：仅 SetVisible(FALSE) 不够——SOUI 的线性布局只在
    // (!IsDisplay() && !IsVisible()) 时才跳过子项，display 仍为 TRUE 时按钮
    // 虽不可见但仍占位。必须同时把 display 置 0 才能真正从布局中移除，
    // 这样按钮行末尾的 weight 占位符才能把按钮推到右侧。
    if (!m_bReplaceMode)
    {
        SWindow *pRow = FindChildByName(L"row_replace");
        if (pRow)
        {
            pRow->SetVisible(FALSE);
            pRow->SetAttribute(L"display", L"0");
        }
        SWindow *pBtn = FindChildByName(L"btn_replace");
        if (pBtn)
        {
            pBtn->SetVisible(FALSE);
            pBtn->SetAttribute(L"display", L"0");
        }
        pBtn = FindChildByName(L"btn_replace_all");
        if (pBtn)
        {
            pBtn->SetVisible(FALSE);
            pBtn->SetAttribute(L"display", L"0");
        }
    }

    if (pFind)
        pFind->SetFocus();

    return TRUE;
}

void CFindReplaceDlg::OnClose()
{
    EndDialog(IDCANCEL);
}

void CFindReplaceDlg::OnFindNext()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoFindNext(true);
}

void CFindReplaceDlg::OnFindPrev()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoFindNext(false);
}

void CFindReplaceDlg::OnReplace()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoReplace(false);
}

void CFindReplaceDlg::OnReplaceAll()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoReplace(true);
}

// 把对话框上的当前输入同步回主窗口（主窗口据此执行查找/替换）
void CFindReplaceDlg::PushParamsToOwner()
{
    if (!m_pOwner)
        return;
    m_pOwner->SetFindParams(GetFindText(), GetReplaceText(), IsMatchCase(), IsWholeWord(),
                            IsRegex());
}

void CFindReplaceDlg::OnBtnClose()
{
    EndDialog(IDCANCEL);
}
