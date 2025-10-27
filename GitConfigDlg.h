#pragma once

#include "AK/Wwise/SourceControl/ISourceControl.h"

#include <memory>
#include <string>

class GitRepo;

class GitConfigDlg : public AK::Wwise::ISourceControlDialogBase
{
public:
	GitConfigDlg(
		AK::Wwise::ISourceControlUtilities* in_pUtilities,
		std::shared_ptr<GitRepo> in_pGitRepo,
		LPCWSTR in_sVersion
	);

	// ISourceControlDialogBase implementation
	virtual HINSTANCE GetResourceHandle() const;
	virtual void GetDialog(UINT& out_uiDialogID) const;
	virtual bool Help(HWND in_hWnd) const;
	virtual bool HasHelp() const;
	virtual bool WindowProc(HWND in_hWnd, UINT in_message, WPARAM in_wParam, LPARAM in_lParam, LRESULT& out_lResult);

private:
	bool OnInitDialog(HWND in_hWnd);
	bool OnOK(HWND in_hWnd);
	void OnChooseRepoPath(HWND in_hWnd);

	AK::Wwise::ISourceControlUtilities* m_pSourceControlUtilities;
	std::weak_ptr<GitRepo> m_pGitRepo;
	std::wstring m_sVersion;
};