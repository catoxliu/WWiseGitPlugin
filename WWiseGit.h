#pragma once

#include "AK/Wwise/SourceControl/ISourceControl.h"

#include <memory>
#include <string>
#include <vector>

class GitRepo;
struct GitStatus;

// Operations ID
enum OperationID
{
    OperationID_None = 0,
    OperationID_Pull,
    OperationID_Fetch,
    OperationID_Stage,
    OperationID_Unstage,
    OperationID_Commit,
    OperationID_Delete,
    OperationID_Reset,
    OperationID_Push,
    OperationID_LfsLock,
    OperationID_LfsUnlock,

    OperationID_ContextMenuCount, // End of the operation IDs shown in the contextual menu
    // Extra operations
};

namespace
{
    const static unsigned int k_uiVersion = 1;
    const static CString k_csRegFolder = L"Version 1\\";
    const static CString k_csRegKeyRepoPath = L"GitRepoPath";
    const static CString k_csRegKeyUser = L"GitUser";
};

class WWiseGit : public AK::Wwise::ISourceControl
{
public:
    struct ProgressDialog
    {
    public:
        ProgressDialog(
            AK::Wwise::ISourceControlOperationProgress* progress,
            LPCWSTR msg,
            bool bWaitForOK = false
        ) : 
        m_pProgress(nullptr),
        m_bWaitForOK(bWaitForOK)
        {
            if(progress && !progress->IsCanceled())
            {
                progress->ShowProgress();
                progress->AddLogMessage(msg);
                m_pProgress = progress;
            }
        };
        ~ProgressDialog()
        {
            if(m_pProgress)
            {
                m_pProgress->OperationCompleted(m_bWaitForOK);
            }
        };
    private:
        AK::Wwise::ISourceControlOperationProgress* m_pProgress;
        bool m_bWaitForOK;
    };
public:
	WWiseGit();
	virtual ~WWiseGit();

    // ISourceControl implementation
    // Initializing and Terminating the Plug-in Instance
    virtual void Init(AK::Wwise::ISourceControlUtilities* in_pUtilities, bool in_bAutoAccept) override;

    // Initializing and Terminating the Plug-in Instance
    virtual void Term() override;

    // Destroying the Plug-in Instance
    virtual void Destroy() override;

    // Plug-in configuration
    virtual bool ShowConfigDlg() override;

    // Contextual Menu
    virtual AK::Wwise::ISourceControl::OperationResult GetOperationList(
        OperationMenuType in_menuType,
        const StringList& in_rFilenameList,
        OperationList& out_rOperationList
    ) override;

    // Wwise needs to know the effect of an operation
    virtual DWORD GetOperationEffect(
        DWORD in_dwOperationID
    ) override;

    // Get operation name
    virtual LPCWSTR GetOperationName(
        DWORD in_dwOperationID
    ) override;

    // File Manager Dialog
    virtual AK::Wwise::ISourceControl::OperationResult GetFileStatus(
        const StringList& in_rFilenameList,
        FilenameToStatusMap& out_rFileStatusMap,
        DWORD in_dwTimeoutMs = INFINITE
    ) override;

    // Project Explorer Icons Refresh
    virtual AK::Wwise::ISourceControl::OperationResult GetFileStatusIcons(
        const StringList& in_rFilenameList,
        FilenameToIconMap& out_rFileIconsMap,
        DWORD in_dwTimeoutMs = INFINITE
    ) override;

    /// Combines GetFileStatus() and GetFileStatusIcons() to get the source control file icons and the text to be displayed in the 'Status' and 'Owners'
    /// columns of the File Manager.
    /// \return The result of the operation
    virtual AK::Wwise::ISourceControl::OperationResult GetFileStatusAndIcons(
        const StringList& in_rFilenameList,		///< A list of the file names for which Wwise needs to get the icons
        FilenameToStatusMap& out_rFileStatusMap,///< The returned 'Filename To Status' map
        FilenameToIconMap& out_rFileIconsMap,	///< The returned 'Filename To Icons' map
        DWORD in_dwTimeoutMs = INFINITE			///< The maximum timeout in millisecond for the request to be cancelled, pass INFINITE for no timeout
    ) override;

    // File Manager Dialog
    virtual AK::Wwise::ISourceControl::OperationResult GetMissingFilesInDirectories(
        const StringList& in_rDirectoryList,
        StringList& out_rFilenameList
    ) override;

    /// This methods returns whether the specified operation can be applied to each file.
    /// \return The result of the operation	
    virtual AK::Wwise::ISourceControl::OperationResult CheckFilesForOperation(
        DWORD in_dwOperationID,						///< The operation to verify on each file
        const StringList& in_rFilenameList,			///< The files to query
        BooleanList& out_rFileStatusList			///< Out: For each file in in_rFilenameList, whether in_dwOperationID can be applied.
    ) override;

    /// This methods returns the list files that can be committed
    /// \return The result of the operation	
    virtual AK::Wwise::ISourceControl::OperationResult GetFilesForOperation(
        DWORD in_dwOperationID,						///< The operation to verify on each file
        const StringList& in_rFilenameList,			///< The files to query
        StringList& out_rFilenameList,				///< Out: The files that can have the operation done
        FilenameToStatusMap& out_rFileStatusMap		///< Out: The file status of all files
    ) override;

    /// This methods returns a boolean for each file, indicating whether the file is under source control.
    /// \return The result of the operation	
    virtual AK::Wwise::ISourceControl::OperationResult FilesUnderSourceControl(
        const StringList& in_rFilenameList,			///< The files to query
        BooleanList& out_rFileStatusList			///< Out: List of source control file status.
    ) override;

    // Execution of a Source Control Operation
    [[nodiscard]] virtual AK::Wwise::ISourceControl::IOperationResult* DoOperation(
        DWORD in_dwOperationID,
        const StringList& in_rFilenameList,
        const StringList* in_pTargetFilenameList = NULL
    ) override;

    // Creation or Modification of Files in Wwise
    virtual AK::Wwise::ISourceControl::OperationResult PreCreateOrModify(
        const StringList& in_rFilenameList,
        CreateOrModifyOperation in_eOperation,
        bool& out_rContinue
    ) override;

    // Creation or Modification of Files in Wwise
    virtual AK::Wwise::ISourceControl::OperationResult PostCreateOrModify(
        const StringList& in_rFilenameList,
        CreateOrModifyOperation in_eOperation,
        bool& out_rContinue
    ) override;

    // A static method to get the plug-in information class, refer to Source Control Plug-in Information Class 
    // for more information about this method.
    static void GetPluginInfo(PluginInfo& out_rPluginInfo);

private:
    AK::Wwise::ISourceControl::OperationResult GetFileStatusAndIconsImpl(
        const StringList& in_rFilenameList,		///< A list of the file names for which Wwise needs to get the icons
        FilenameToStatusMap* out_pFileStatusMap,///< The returned 'Filename To Status' map
        FilenameToIconMap* out_pFileIconsMap	///< The returned 'Filename To Icons' map
    );
    int GetFileStatusIconIndex(
        const GitStatus& gitStatus,
        const bool isFileLocked,
        const bool isLockedByCurrentUser,
        const bool isFileChangedOnServer
    ) const;
    void LogToProgressDialog(const std::string& message) const;
    void PopupErrorMessage(const std::string& message) const;
    void PopupErrorMessage(const std::vector<std::string>& messages) const;

    void ValidateGitRepoPath();
    void SaveGitRepoPathToReg() const;
    bool RunCommand(
        std::string command,
        std::vector<std::string>& results
    );

    inline void CopyStringVectorToList(
		const std::vector<std::string>& strVec,
		StringList& list
	) const;
    inline std::string AsString(const std::wstring& wstr) const;
    inline std::wstring AsWString(const std::string& str) const;
    std::vector<std::string> GetGitFilesAbsolutePath(const std::vector<std::string>& files) const;
    CString GitStatusToString(const GitStatus status) const;
    void AddOperationToContextMenu(
        const DWORD in_dwOperationID,
        const bool in_bEnabled,
        OperationList& out_rOperationList
    );

    // Operations
    void GitFetch();
    void GitPull();
    void GitPush();
    void GitStage(const StringList& in_rFilenameList);
    void GitUnstage(const StringList& in_rFilenameList);
    void GitReset(const StringList& in_rFilenameList);
    void GitCommit(const StringList& in_rFilenameList);
    void GitLfsRefresh();
    void GitLfsLock(const StringList& in_rFilenameList);
    void GitLfsUnlock(const StringList& in_rFilenameList);

private:
    // status icons
    HICON* m_icons;
    
    // Members
    AK::Wwise::ISourceControlUtilities* m_pSourceControlUtilities;

    std::shared_ptr<GitRepo> m_pRepo;
};
