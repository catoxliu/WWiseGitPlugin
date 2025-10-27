#include "pch.h"
#include "resource.h"

#include "GitConfigDlg.h"
#include "GitRepo.h"

GitConfigDlg::GitConfigDlg(
    AK::Wwise::ISourceControlUtilities* in_pUtilities,
    std::shared_ptr<GitRepo> in_pGitRepo,
    LPCWSTR in_sVersion)
    : m_pSourceControlUtilities(in_pUtilities),
    m_pGitRepo(in_pGitRepo)
{
    m_sVersion = std::wstring(L"Git Plugin Version: ") + std::wstring(in_sVersion);
}

HINSTANCE GitConfigDlg::GetResourceHandle() const
{
    AFX_MANAGE_STATE(::AfxGetStaticModuleState());
    return ::AfxGetResourceHandle();
}

void GitConfigDlg::GetDialog(UINT& out_uiDialogID) const
{
    out_uiDialogID = IDD_GIT_CONFIG;
}

bool GitConfigDlg::HasHelp() const
{
    return false;
}

bool GitConfigDlg::Help(HWND in_hWnd) const
{
    return false;
}

bool GitConfigDlg::WindowProc(HWND in_hWnd, UINT in_message, WPARAM in_wParam, LPARAM in_lParam,
    LRESULT& out_lResult)
{
    bool bReturn = false;
    if(in_message == WM_INITDIALOG)
    {
        OnInitDialog(in_hWnd);
    }
    // For example: Catch window command actions (only for the main dialog) to enable/disable controls
    else if(in_message == WM_COMMAND)
    {
        // Notification code
        switch(HIWORD(in_wParam))
        {
        case BN_CLICKED:
            // Check which button was clicked

            switch(LOWORD(in_wParam))
            {
            case IDOK:
                bReturn = OnOK(in_hWnd);
                break;
            case IDCANCEL:
                break;
            case IDC_EDIT_REPO_PATH:
                OnChooseRepoPath(in_hWnd);
                bReturn = true;

            }
        } // End switch hi word (notification code)
    } // End command window event
    // Return False to let the parent window deal with the message. Return True
    // for messages you don't want the parent window to handle.
    return bReturn;
}

bool GitConfigDlg::OnInitDialog(HWND in_hWnd)
{
    auto repo = m_pGitRepo.lock();
    if(!repo)
    {
        return false;
    }

    auto path = repo->GetRepoRootPath();
    std::wstring wpath(path.begin(), path.end());
    SetDlgItemText(in_hWnd, IDC_REPO_PATH, wpath.c_str());
    SetDlgItemText(in_hWnd, IDC_STATIC_VERSION, m_sVersion.c_str());

    return true;
}

bool GitConfigDlg::OnOK(HWND in_hWnd)
{
    PostMessage(in_hWnd, WM_CLOSE, 0, 0);
    auto repo = m_pGitRepo.lock();
    if(!repo)
    {
        return false;
    }
    return true;
}

void GitConfigDlg::OnChooseRepoPath(HWND in_hWnd)
{
    const UINT pathSize = 256;
    TCHAR out_pszChoosenPath[pathSize];
    auto result = m_pSourceControlUtilities->ShowBrowseForFolderDialog(
        TEXT("Choose the WWise git repo"),
        out_pszChoosenPath,
        pathSize,
        NULL
    );

    if(result)
    {
        if(auto repo = m_pGitRepo.lock())
        {
            std::wstring newPath(out_pszChoosenPath);
            repo->SetRepoRootPath(std::string(newPath.begin(), newPath.end()));
        }
        SetDlgItemText(in_hWnd, IDC_REPO_PATH, out_pszChoosenPath);
    }
}