#include "pch.h"

#include "resource.h"

#include "WWiseGit.h"
#include "GitConfigDlg.h"
#include "GitRepo.h"

#include <filesystem>

#define GITPLUGIN_VERSION L"v0.3"
#define GITPLUGIN_VERSION_NUM 2

namespace
{
    static const CString s_operationNames[OperationID::OperationID_ContextMenuCount] =
    {
        _T("UNKNOWN"),
		_T("Pull"),
		_T("Fetch"),
        _T("Stage"),
        _T("Unstage"),
        _T("Commit"),
        _T("Delete"),
        _T("Revert"),
        _T("Push"),
        _T("LfsLock"),
        _T("LfsUnlock"),
	};

    enum IconsIndexes
    {
        IconsIndexes_LOCKED_ONLY = 0,
        IconsIndexes_MODIFIED,
        IconsIndexes_NEW_FILE,
        IconsIndexes_NOCHANGE,
        IconsIndexes_OTHER_LOCKED,
        IconsIndexes_MODIFIED_OTHER_LOCKED,
        IconsIndexes_OUTDATED_LOCKED_ONLY,
        IconsIndexes_OUTDATED_MODIFIED,
        IconsIndexes_OUTDATED_OUTDATED_NOCHANGE,
        IconsIndexes_OUTDATED_OTHER_LOCKED,
        IconsIndexes_OUTDATED_MODIFIED_OTHER_LCOKED,

        IconsIndexes_Count
    };

    const static UINT k_tooltipIcons[] = {
        IDI_GIT_LOCKED_ONLY                   ,
        IDI_GIT_MODIFIED                      ,
        IDI_GIT_NEW_FILE                      ,
        IDI_GIT_NOCHANGE                      ,
        IDI_GIT_OTHER_LOCKED                  ,
        IDI_GIT_MODIFIED_OTHER_LOCKED         ,
        IDI_GIT_OUTDATED_LOCKED_ONLY          ,
        IDI_GIT_OUTDATED_MODIFIED             ,
        IDI_GIT_OUTDATED_OUTDATED_NOCHANGE    ,
        IDI_GIT_OUTDATED_OTHER_LOCKED         ,
        IDI_GIT_OUTDATED_MODIFIED_OTHER_LCOKED,
    };

    const static CString k_tooltipText[] = {
        _T("locked file without local changes"),
        _T("locally changed"),
        _T("new created local file"),
        _T("no local changes"),
        _T("locked by others"),
        _T("locked by others but changed locally"),
        _T("the file has already changed on server, but locked without local changes"),
        _T("the file has already changed on server, but changed locally"),
        _T("the file has already changed on server, no local changes"),
        _T("the file has already changed on server, others hold the lock"),
        _T("the file has already changed on server, but changed locally and others hold the lock"),
    };
}

WWiseGit::WWiseGit()
{
    // Load icons
    m_icons = new HICON[IconsIndexes_Count];

    for (unsigned int i = 0; i < IconsIndexes_Count; ++i)
    {
        m_icons[i] = ::LoadIcon(AfxGetStaticModuleState()->m_hCurrentResourceHandle, MAKEINTRESOURCE(k_tooltipIcons[i]));
    }
}

WWiseGit::~WWiseGit()
{
    delete[] m_icons;
}

void WWiseGit::GetPluginInfo(PluginInfo& out_rPluginInfo)
{
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    
    CString csName;
    csName = _T("Git");
    out_rPluginInfo.m_bstrName = csName.AllocSysString();
    out_rPluginInfo.m_uiVersion = GITPLUGIN_VERSION_NUM;

    out_rPluginInfo.m_bShowConfigDlgAvailable = true;
    out_rPluginInfo.m_bStatusIconAvailable = true;

    out_rPluginInfo.m_dwUpdateCommandID = OperationID_Pull;
    out_rPluginInfo.m_dwCommitCommandID = OperationID_Commit;
    out_rPluginInfo.m_dwRenameCommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwMoveCommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwAddCommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwDeleteCommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwRevertCommandID = OperationID_Reset;
    out_rPluginInfo.m_dwDiffCommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwCheckOutCommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwRenameNoUICommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwMoveNoUICommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwAddNoUICommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwDeleteNoUICommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
    out_rPluginInfo.m_dwRevertNoUICommandID = OperationID_Reset;
    out_rPluginInfo.m_dwCheckOutNoUICommandID = AK::Wwise::SourceControlConstant::s_dwInvalidOperationID;
}

void WWiseGit::Init(AK::Wwise::ISourceControlUtilities* in_pUtilities, bool in_bAutoAccept)
{
    m_pSourceControlUtilities = in_pUtilities;

    TCHAR szValue[MAX_PATH] = {};
    ULONG size = MAX_PATH;

    m_pSourceControlUtilities->GetUserPreferenceString(k_csRegFolder + k_csRegKeyRepoPath, szValue, size);
    m_pRepo = std::make_shared<GitRepo>(AsString(std::wstring(szValue)));
    ValidateGitRepoPath();
}

void WWiseGit::ValidateGitRepoPath()
{
    if(!m_pRepo->IsValidGitRepo())
    {
        const std::string path = m_pRepo->GetRepoRootPath();
        std::string errorMsg("Could not find a valid git repository at " + path + ". Please set the path to the root of the WWise project.");
        PopupErrorMessage(errorMsg);
    }
    else
    {
        GitFetch();
    }
}

void WWiseGit::SaveGitRepoPathToReg() const
{
    auto strRepoPath = m_pRepo->GetRepoRootPath();
    m_pSourceControlUtilities->SetUserPreferenceString(
        k_csRegFolder + k_csRegKeyRepoPath,
        AsWString(strRepoPath).c_str()
    );
}

void WWiseGit::Term()
{
    SaveGitRepoPathToReg();
    m_pSourceControlUtilities = NULL;
}

void WWiseGit::Destroy()
{
    delete this;
}

bool WWiseGit::ShowConfigDlg()
{
    GitConfigDlg configurationDialog(
        m_pSourceControlUtilities,
        m_pRepo,
        GITPLUGIN_VERSION
    );

    LRESULT uiResult = m_pSourceControlUtilities->CreateModalCustomDialog(&configurationDialog);

    if(uiResult != IDOK)
    {
        return false;
    }

    SaveGitRepoPathToReg();
    ValidateGitRepoPath();

    return m_pRepo->IsValidGitRepo();
}

void WWiseGit::PopupErrorMessage(const std::vector<std::string>& in_rMessages) const
{
	std::string errorMsg;
	for(auto& msg : in_rMessages)
	{
		errorMsg += msg + "\n";
	}
	PopupErrorMessage(errorMsg);
}

void WWiseGit::PopupErrorMessage(const std::string& in_rMessage) const
{
    m_pSourceControlUtilities->MessageBox(
        NULL,
        AsWString(in_rMessage).c_str(),
        L"Git Error",
        MB_OK
    );
}

void WWiseGit::LogToProgressDialog(const std::string& in_rMessage) const
{
    if(auto progress = m_pSourceControlUtilities->GetProgressDialog())
    {
        progress->AddLogMessage(AsWString(in_rMessage).c_str());
    }
}

inline void WWiseGit::CopyStringVectorToList(const std::vector<std::string>& strVec, StringList& list) const
{
    for(const auto& str : strVec)
    {
        list.AddTail(AsWString(str).c_str());
    }
}

inline std::string WWiseGit::AsString(const std::wstring& wstr) const
{
    std::string str(wstr.length(), 0);
    std::transform(wstr.begin(), wstr.end(), str.begin(), [](wchar_t c) {
        return (char)c;
    });
    return str;
}

inline std::wstring WWiseGit::AsWString(const std::string& str) const
{
    return std::wstring(str.begin(), str.end());
}

std::vector<std::string> WWiseGit::GetGitFilesAbsolutePath(const std::vector<std::string>& files) const
{
    const auto& gitRootPath = std::filesystem::path(m_pRepo->GetRepoRootPath());
    std::vector<std::string> absPaths;
    for(const auto& file : files)
    {
        auto absPath = gitRootPath / file;
        absPaths.push_back(absPath.make_preferred().string());
    }
    return absPaths;
}

CString WWiseGit::GitStatusToString(const GitStatus status) const
{
    if(
        status.workStatus == GitWorktreeStatus::GWS_NONE
        && status.indexStatus != GitIndexStatus::GIS_NONE
    )
    {
        switch(status.indexStatus)
        {
        case GitIndexStatus::GIS_COPY:
            return CString(L"Staged_Copy");
        case GitIndexStatus::GIS_DELETED:
            return CString(L"Staged_Delete");
        case GitIndexStatus::GIS_IGNORE:
            return CString(L"Staged_Ignore");
        case GitIndexStatus::GIS_MODIFIED:
            return CString(L"Staged");
        case GitIndexStatus::GIS_NEWADD:
            return CString(L"Staged_NewFile");
        case GitIndexStatus::GIS_RENAME:
            return CString(L"Staged_Rename");
        case GitIndexStatus::GIS_TYPE_CHANGED:
            return CString(L"Staged_TypeChanged");
        case GitIndexStatus::GIS_UNKNOWN:
            return CString(L"Staged_Unknown");
        case GitIndexStatus::GIS_UNTRACKED:
            return CString(L"Staged_Untracked");
        }
	}
    switch(status.workStatus)
    {
    case GitWorktreeStatus::GWS_NEWADD:
        return CString(L"NewAdd");
    case GitWorktreeStatus::GWS_UNTRACKED:
        return CString(L"New");
    case GitWorktreeStatus::GWS_MODIFIED:
        return CString(L"Modified");
    case GitWorktreeStatus::GWS_DELETED:
        return CString(L"Deleted");
    case GitWorktreeStatus::GWS_COPY:
        return CString(L"Copied");
    case GitWorktreeStatus::GWS_RENAME:
        return CString(L"Rename");
    case GitWorktreeStatus::GWS_TYPE_CHANGED:
        return CString(L"TypeChanged");
    case GitWorktreeStatus::GWS_IGNORE:
        return CString(L"Ignore");
    case GitWorktreeStatus::GWS_UNKNOWN:
        return CString(L"Unknown");
    default:
        return CString(L"");
    }
}

bool WWiseGit::RunCommand(
    std::string command,
    std::vector<std::string>& results
)
{
    LogToProgressDialog("Run git command: " + command);
    std::vector<std::string> errors;
    bool bSuccess = m_pRepo->RunCommand(command, results, errors);
    if(!bSuccess)
    {
        errors.insert(errors.begin(), "Command " + command + " failed with errors: \n");
        PopupErrorMessage(errors);
    }
    return bSuccess;
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetMissingFilesInDirectories(
    const StringList& in_rDirectoryList,
    StringList& out_rFilenameList
)
{
    // Progress dialog will deadlock the WWise application here
    // ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"GetMissingFilesInDirectories", true);
    //The plug-in must not include files located in subdirectories of the given directories.

    // These are deleted files but not stage in git.

    std::vector<std::string> deletedFiles;
    bool bSuccess = RunCommand("ls-files --deleted", deletedFiles);
    deletedFiles = GetGitFilesAbsolutePath(deletedFiles);

    if(!bSuccess)
    {
        return AK::Wwise::ISourceControl::OperationResult_Failed;
    }

    std::vector<std::string> targetDirs, validFiles;
    for(auto pos = in_rDirectoryList.GetHeadPosition(); pos; )
    {
        auto directory = AsString(std::wstring(in_rDirectoryList.GetNext(pos)));
        targetDirs.push_back(directory);
    }
    for(const auto& deletedFile : deletedFiles)
    {
        for(const auto& targetDir : targetDirs)
        {
            if(deletedFile.find(targetDir) != std::string::npos)
            {
				validFiles.push_back(deletedFile);
				break;
			}
		}
	}
    CopyStringVectorToList(validFiles, out_rFilenameList);
    
    return AK::Wwise::ISourceControl::OperationResult_Succeed;
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetFileStatus(
    const StringList& in_rFilenameList,
    FilenameToStatusMap& out_rFileStatusMap,
    DWORD in_dwTimeoutMs
)
{
    return GetFileStatusAndIconsImpl(
        in_rFilenameList,
        &out_rFileStatusMap,
        nullptr
    );
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetFileStatusIcons(
    const StringList& in_rFilenameList,
    FilenameToIconMap& out_rFileIconsMap,
    DWORD in_dwTimeoutMs
)
{
    return GetFileStatusAndIconsImpl(
        in_rFilenameList,
        nullptr,
        &out_rFileIconsMap
    );
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetFileStatusAndIcons(
    const StringList& in_rFilenameList,
    FilenameToStatusMap& out_rFileStatusMap,
    FilenameToIconMap& out_rFileIconsMap,
    DWORD in_dwTimeoutMs
)
{
    return GetFileStatusAndIconsImpl(
        in_rFilenameList,
        &out_rFileStatusMap,
        &out_rFileIconsMap
    );
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetFileStatusAndIconsImpl(
    const StringList& in_rFilenameList,
    FilenameToStatusMap* out_pFileStatusMap,
    FilenameToIconMap* out_pFileIconsMap
)
{
    //ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"GetFileStatusAndIconsImpl", true);

    //The memory of the string members of AK::Wwise::ISourceControl::FilenameToStatusMapItem must be allocated using the SysAllocString function
    
    std::vector<std::string> errors;
    const auto& currentUserName = m_pRepo->GetRepoUserName();
    for (auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        // TODO: generated bank is outside WWise project folder, ignore it for now.
        const auto& filenameStr = AsString(std::wstring(filename));
        if (!m_pRepo->IsFileInRepo(filenameStr))
        {
            continue;
        }

        GitStatus fileGitStatus;
        bool bSuccess = m_pRepo->GetFileGitStatus(filenameStr, fileGitStatus, errors);

        if (!bSuccess)
        {
            PopupErrorMessage(errors);
            return AK::Wwise::ISourceControl::OperationResult_Failed;
        }

        std::string fileLockUser;
        bSuccess = m_pRepo->GetFileLfsLockUser(filenameStr, fileLockUser, errors);
        if (!bSuccess)
        {
            PopupErrorMessage(errors);
            return AK::Wwise::ISourceControl::OperationResult_Failed;
        }

        if (out_pFileIconsMap)
        {
            const bool isFileChangedOnServer = m_pRepo->IsFileChangedOnServer(
                filenameStr,
                errors
            );
            if (!errors.empty())
            {
                PopupErrorMessage(errors);
                return AK::Wwise::ISourceControl::OperationResult_Failed;
            }
            auto iconIndex = GetFileStatusIconIndex(
                fileGitStatus,
                !fileLockUser.empty(),
                currentUserName == fileLockUser,
                isFileChangedOnServer
            );
            FilenameToIconMapItem itemIcon;

            itemIcon.m_bstrToolTip = k_tooltipText[iconIndex].AllocSysString();
            itemIcon.m_hIcon = m_icons[iconIndex];
            out_pFileIconsMap->SetAt(filename, itemIcon);
        }

        if (out_pFileStatusMap)
        {
            FilenameToStatusMapItem itemStatus;

            itemStatus.m_bstrStatus = GitStatusToString(fileGitStatus).AllocSysString();
            itemStatus.m_bstrOwner = ::SysAllocString(AsWString(fileLockUser).c_str());
            out_pFileStatusMap->SetAt(filename, itemStatus);
        }
    }
	return AK::Wwise::ISourceControl::OperationResult_Succeed;
}

int WWiseGit::GetFileStatusIconIndex(
    const GitStatus& gitStatus,
    const bool isFileLocked,
    const bool isLockedByCurrentUser,
    const bool isFileChangedOnServer
) const
{
    const bool isFileChangedLocally = gitStatus.indexStatus != GitIndexStatus::GIS_NONE || gitStatus.workStatus != GitWorktreeStatus::GWS_NONE;
    if (isFileChangedOnServer)
    {
        if (isFileLocked)
        {
            if (isLockedByCurrentUser)
            {
                if (isFileChangedLocally)
                {
                    return IconsIndexes_OUTDATED_MODIFIED;
                }
                else
                {
                    return IconsIndexes_OUTDATED_LOCKED_ONLY;
                }
            }
            else
            {
                if (isFileChangedLocally)
                {
                    return IconsIndexes_OUTDATED_MODIFIED_OTHER_LCOKED;
                }
                else
                {
                    return IconsIndexes_OUTDATED_OTHER_LOCKED;
                }
            }
        }
        else
        {
        	if (isFileChangedLocally)
			{
				return IconsIndexes_OUTDATED_MODIFIED;
			}
			else
			{
				return IconsIndexes_OUTDATED_OUTDATED_NOCHANGE;
			}
        }
    }
    else
    {
        if (isFileLocked)
        {
            if (isLockedByCurrentUser)
            {
                if (isFileChangedLocally)
                {
                    return IconsIndexes_MODIFIED;
                }
                else
                {
                    return IconsIndexes_LOCKED_ONLY;
                }
            }
            else
            {
                if (isFileChangedLocally)
                {
                    return IconsIndexes_MODIFIED_OTHER_LOCKED;
                }
                else
                {
                    return IconsIndexes_OTHER_LOCKED;
                }
            }
        }
        else
        {
            if (isFileChangedLocally)
            {
                return IconsIndexes_MODIFIED;
            }
            else
            {
                return IconsIndexes_NOCHANGE;
            }
        }
    }
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::CheckFilesForOperation(
    DWORD in_dwOperationID,
    const StringList& in_rFilenameList,
    BooleanList& out_rFileStatusList
)
{
    // In most cases, if the file is in the git repo, all actions are allowed.
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        out_rFileStatusList.AddTail(
            m_pRepo->IsFileInRepo(AsString(std::wstring(filename)))
        );
    }
    return AK::Wwise::ISourceControl::OperationResult_Succeed;
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetFilesForOperation(
    DWORD in_dwOperationID,
    const StringList& in_rFilenameList,
    StringList& out_rFilenameList,
    FilenameToStatusMap& out_rFileStatusMap
)
{
    // for m_dwCommitCommandID operation, in files is empty, but need to return all ready-to-stage files.
    if(in_dwOperationID == OperationID_Commit)
    {
        std::vector<std::string> results;
        bool success = RunCommand("status --porcelain", results);
        if(!success)
        {
            return OperationResult_Failed;
        }
        const auto rootPath = std::filesystem::path(m_pRepo->GetRepoRootPath());
        for(const auto& result : results)
        {
            if(result.length() < 4)
            {
                continue;
            }
            const auto gitStatus = GitRepo::GetGitStatusFromStr(result);
            auto filename = result.substr(3, result.length() - 3);
            // filename will be quoted if there's space in it.
            if(filename[0] == '"')
            {
                filename = filename.substr(1, filename.length() - 2);
            }

            const auto fullPath = ::SysAllocString(AsWString((rootPath / filename).string()).c_str());
            out_rFilenameList.AddTail(fullPath);
            FilenameToStatusMapItem fileStatus;
            fileStatus.m_bstrStatus = GitStatusToString(gitStatus).AllocSysString();
            fileStatus.m_bstrOwner = SysAllocString(L"");
            out_rFileStatusMap.SetAt(fullPath, fileStatus);
        }
        return OperationResult_Succeed;
    }
    auto result = GetFileStatusAndIconsImpl(
        in_rFilenameList,
        &out_rFileStatusMap,
        nullptr
    );
    for(auto pos = out_rFileStatusMap.GetStartPosition(); pos; )
    {
        LPCWSTR filename;
        FilenameToStatusMapItem status;
        out_rFileStatusMap.GetNextAssoc(pos, filename, status);
        out_rFilenameList.AddTail(filename);
    }
    return result;
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::FilesUnderSourceControl(
    const StringList& in_rFilenameList,
    BooleanList& out_rFileStatusList
)
{
    std::vector<std::string> errors;
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        GitStatus fileGitStatus;
        bool bSuccess = m_pRepo->GetFileGitStatus(AsString(std::wstring(filename)), fileGitStatus, errors);

        bool bUnderSourceControl = bSuccess && fileGitStatus.workStatus != GitWorktreeStatus::GWS_UNTRACKED;
        out_rFileStatusList.AddTail(bUnderSourceControl);
    }
    return AK::Wwise::ISourceControl::OperationResult_Succeed;
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::GetOperationList(
    OperationMenuType in_menuType,
    const StringList& in_rFilenameList,
    OperationList& out_rOperationList
)
{
    switch(in_menuType)
    {
    case OperationMenuType_WorkUnits:
        break;
    case OperationMenuType_Sources:
        break;
    case OperationMenuType_Generated:
        // Currently, no menu for generated banks
        return AK::Wwise::ISourceControl::OperationResult_NotImplemented;
    case OperationMenuType_Explorer:
        break;
    }
    
    std::vector<std::string> errors;
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        if(!m_pRepo->IsFileInRepo(filenameStr))
        {
            continue;
        }

        GitStatus fileGitStatus;
        bool bSuccess = m_pRepo->GetFileGitStatus(filenameStr, fileGitStatus, errors);

        if(!bSuccess)
        {
            PopupErrorMessage(errors);
            return AK::Wwise::ISourceControl::OperationResult_Failed;
        }

        switch(fileGitStatus.workStatus)
        {
            case GitWorktreeStatus::GWS_UNTRACKED:
            case GitWorktreeStatus::GWS_MODIFIED:
            case GitWorktreeStatus::GWS_DELETED:
				AddOperationToContextMenu(OperationID_Stage, true, out_rOperationList);
                AddOperationToContextMenu(OperationID_Reset, true, out_rOperationList);
				break;
        }

        switch(fileGitStatus.indexStatus)
        {
            case GitIndexStatus::GIS_MODIFIED:
            case GitIndexStatus::GIS_NEWADD:
            case GitIndexStatus::GIS_DELETED:
                AddOperationToContextMenu(OperationID_Unstage, true, out_rOperationList);
                break;
        }
    }

    AddOperationToContextMenu(OperationID_Fetch, true, out_rOperationList);
    AddOperationToContextMenu(OperationID_Push, true, out_rOperationList);
    AddOperationToContextMenu(OperationID_LfsUnlock, true, out_rOperationList);
    return OperationResult_Succeed;
}

void WWiseGit::AddOperationToContextMenu(
    const DWORD in_dwOperationID,
    const bool in_bEnabled,
    OperationList& out_rOperationList
)
{
    for(auto pos = out_rOperationList.GetHeadPosition(); pos; )
    {
        const auto& operation = out_rOperationList.GetNext(pos);
        if(operation.m_dwOperationID == in_dwOperationID)
        {
            return;
        }
    }
    OperationListItem fetchItem;
    fetchItem.m_dwOperationID = in_dwOperationID;
    fetchItem.m_bEnabled = in_bEnabled;
    out_rOperationList.AddTail(fetchItem);
}

DWORD WWiseGit::GetOperationEffect(
    DWORD in_dwOperationID
)
{
    // When a file changes on the hard drive during a source control operation, 
    // Wwise detects the change and asks the user to reload the project. 
    // If users had pending changes (that is, the project is dirty) and are asked to reload, 
    // their changes are lost. If users revert the changes to a file that is dirty, 
    // choose not to reload the project, and then save the changes, they may overwrite the newly-updated file.
    // AK::Wwise::ISourceControl::GetOperationEffect uses the information returned to avoid such situations by forcing users to save.
    switch(in_dwOperationID)
    {
    case OperationID_Pull:
    case OperationID_Delete:
    case OperationID_Reset:
        return OperationEffect_LocalContentModification;
    case OperationID_Push:
    case OperationID_Commit: // Since commit action here will also ask people to push
    case OperationID_Fetch:
        return OperationEffect_ServerContentModification;
    }
    // These operation only affect git index
    // OperationID_Stage
    // OperationID_Unstage
    return 0;
}

LPCWSTR WWiseGit::GetOperationName(
    DWORD in_dwOperationID
)
{
    if(in_dwOperationID >= 0 && in_dwOperationID < OperationID_ContextMenuCount)
        return s_operationNames[in_dwOperationID];

    return L"";
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::PreCreateOrModify(
    const StringList& in_rFilenameList,
    CreateOrModifyOperation in_eOperation,
    bool& out_rContinue
)
{
    out_rContinue = true;
    if (in_eOperation == CreateOrModifyOperation_Create)
    {
        return AK::Wwise::ISourceControl::OperationResult_Succeed;
    }

    std::vector<std::string> allErrors, errors;
    const auto& currentUserName = m_pRepo->GetRepoUserName();
    for (auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        if (!m_pRepo->IsFileInRepo(filenameStr) || std::filesystem::is_directory(filenameStr))
        {
            continue;
        }

        std::string gitLfsUser;
        bool bSuccess = m_pRepo->GetFileLfsLockUser(filenameStr, gitLfsUser, errors);
        if (!bSuccess)
        {
            allErrors.push_back("Failed to check " + filenameStr + " lock status with errors: ");
            allErrors.insert(allErrors.end(), errors.begin(), errors.end());
            continue;
        }

        if(gitLfsUser == currentUserName)
		{
			continue;
		}

        if (gitLfsUser.empty())
        {
            bSuccess = m_pRepo->RunCommand("lfs lock \"" + filenameStr + "\"", std::vector<std::string>(), errors);
            if (!bSuccess)
            {
                allErrors.push_back("Failed to lock " + filenameStr + " with errors: ");
                allErrors.insert(allErrors.end(), errors.begin(), errors.end());
            }
            continue;
        }

        allErrors.push_back("File " + filenameStr + " is locked by " + gitLfsUser + ". Continue editing it may result conflicts!");
    }
    if (allErrors.empty())
    {
        return AK::Wwise::ISourceControl::OperationResult_Succeed;
    }

    PopupErrorMessage(allErrors);

    return AK::Wwise::ISourceControl::OperationResult_Succeed;
}

AK::Wwise::ISourceControl::OperationResult WWiseGit::PostCreateOrModify(
    const StringList& in_rFilenameList,
    CreateOrModifyOperation in_eOperation,
    bool& out_rContinue
)
{
    out_rContinue = true;
    if(in_eOperation == CreateOrModifyOperation_Modify)
    {
        return AK::Wwise::ISourceControl::OperationResult_Succeed;
    }
    std::vector<std::string> errors, allErrors;
    for (auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        if (!m_pRepo->IsFileInRepo(filenameStr) || std::filesystem::is_directory(filenameStr))
        {
            continue;
        }

        bool bSuccess = m_pRepo->RunCommand("lfs lock \"" + filenameStr + "\"", std::vector<std::string>(), errors);
        if (!bSuccess)
        {
            allErrors.push_back("Failed to lock " + filenameStr + " with errors: ");
            allErrors.insert(allErrors.end(), errors.begin(), errors.end());
        }
    }
    if (allErrors.empty())
    {
        return AK::Wwise::ISourceControl::OperationResult_Succeed;
    }
    PopupErrorMessage(allErrors);
    return AK::Wwise::ISourceControl::OperationResult_Succeed;
}

AK::Wwise::ISourceControl::IOperationResult* WWiseGit::DoOperation(
    DWORD in_dwOperationID,
    const StringList& in_rFilenameList,
    const StringList* in_pTargetFilenameList
)
{
    switch(in_dwOperationID)
    {
    case OperationID_Commit:
        GitCommit(in_rFilenameList);
        break;
    case OperationID_Fetch:
        GitFetch();
        break;
    case OperationID_Pull:
        GitPull();
        break;
    case OperationID_Push:
        GitPush();
        break;
    case OperationID_Reset:
        GitReset(in_rFilenameList);
        break;
    case OperationID_Stage:
        GitStage(in_rFilenameList);
        break;
    case OperationID_Unstage:
        GitUnstage(in_rFilenameList);
        break;
    case OperationID_LfsLock:
        GitLfsLock(in_rFilenameList);
        break;
    case OperationID_LfsUnlock:
        GitLfsUnlock(in_rFilenameList);
        break;
    default:
        PopupErrorMessage("Unknown Operation: " + std::to_string(in_dwOperationID));
        break;
    }

    return NULL;
}

void WWiseGit::GitCommit(const StringList& in_rFilenameList)
{
    static const int kMaxCommitMessageLength = 1024;
    CString csInput;
    const bool bCancelCommit = m_pSourceControlUtilities->PromptMessage(
        NULL,
        L"Commit Message",
        L"Please enter a commit message",
        csInput.GetBufferSetLength(kMaxCommitMessageLength),
        kMaxCommitMessageLength,
        false
    ) != IDOK;
    if(bCancelCommit)
    {
        return;
    }
    const auto& commitMsg = AsString(csInput.GetString());

    // Since user can choose which files to commit in a dialog not controlled by this plugin.
    // It's better to unstage all files and then staged only user choosen files.
    std::vector<std::string> results;
    const bool bUnstageSuccess = RunCommand("restore --staged .", results);
    if(!bUnstageSuccess)
    {
        return;
    }
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const bool bStageSuccess = RunCommand("add \"" + AsString(std::wstring(filename)) + "\"", results);
        if(!bStageSuccess)
        {
            return;
        }
    }

    const bool bCommitSuccess = RunCommand("commit -m \"" + commitMsg +"\"", results);
    if(!bCommitSuccess)
    {
        return;
    }

    // Ask user if they want to push their changes
    const bool bNoPush = m_pSourceControlUtilities->MessageBoxW(
        NULL,
        L"Do you want to push your commit to server?",
        L"Push Changes?",
        MB_YESNO
    ) != IDYES;
    if(bNoPush)
    {
        return;
    }
    GitPush();
}

void WWiseGit::GitStage(const StringList& in_rFilenameList)
{
    std::vector<std::string> errors;
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        if(!m_pRepo->IsFileInRepo(filenameStr))
        {
            continue;
        }

        GitStatus fileGitStatus;
        bool bSuccess = m_pRepo->GetFileGitStatus(filenameStr, fileGitStatus, errors);
        if(!bSuccess)
        {
            PopupErrorMessage(errors);
            return;
        }

        if(
            fileGitStatus.workStatus != GitWorktreeStatus::GWS_IGNORE 
            && fileGitStatus.workStatus != GitWorktreeStatus::GWS_NONE 
            && fileGitStatus.workStatus != GitWorktreeStatus::GWS_UNKNOWN
        )
        {
            if(!RunCommand("add \"" + filenameStr + "\"", std::vector<std::string>()))
            {
                return;
            }
		}
    }
}

void WWiseGit::GitUnstage(const StringList& in_rFilenameList)
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"git reset files...");
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        const bool bSuccess = RunCommand("restore --staged \"" + filenameStr + "\"", std::vector<std::string>());
        if(!bSuccess)
        {
            return;
        }
    }
}

void WWiseGit::GitReset(const StringList& in_rFilenameList)
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"git unstage files...");
    for(auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        const bool bSuccess = RunCommand("restore \"" + filenameStr + "\"", std::vector<std::string>());
        if(!bSuccess)
        {
			return;
		}
    }
    GitLfsUnlock(in_rFilenameList);
}

void WWiseGit::GitFetch()
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"git fetch from server...");
    std::vector<std::string> results;
    RunCommand("fetch --prune", results);
    GitLfsRefresh();
}

void WWiseGit::GitPush()
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"check if anything to push...");
    std::vector<std::string> results;
    RunCommand("log --oneline origin/main..HEAD", results);
    if(results.empty())
    {
        PopupErrorMessage("Nothing to push.");
        return;
    }
    results.clear();
    // Get merge base commit so we can have all committed files
    bool bSuccess = RunCommand("merge-base HEAD origin/main", results);
    if (!bSuccess || results.empty() || results[0].empty())
    {
        PopupErrorMessage("Failed to get merge-base commit hash!");
        return;
    }
    const auto mergeBaseCommit = results[0];
    results.clear();
    bSuccess = RunCommand("diff --name-only HEAD " + mergeBaseCommit, results);
    if (!bSuccess || results.empty() || results[0].empty())
    {
        PopupErrorMessage("Failed to get committed files!");
        return;
    }
    m_pSourceControlUtilities->GetProgressDialog()->AddLogMessage(L"git push to server...");
    bool bPushSuccess = RunCommand("push -v", std::vector<std::string>());
    if (bPushSuccess)
    {
        for (const auto& file : results)
        {
            m_pRepo->RunCommand("lfs unlock \"" + file + "\"", std::vector<std::string>(), std::vector<std::string>());
        }
    }
    GitLfsRefresh();
}

void WWiseGit::GitPull()
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"pull latest main from server...");
    std::vector<std::string> results;
    RunCommand("pull --rebase -q", results);
    GitLfsRefresh();
}

void WWiseGit::GitLfsRefresh()
{
    std::vector<std::string> errors;
    if (!m_pRepo->RefreshGitLFSLocks(errors))
    {
        errors.insert(errors.begin(), "failed to refresh git lfs locks, with errors:");
        PopupErrorMessage(errors);
    }
}

void WWiseGit::GitLfsLock(const StringList& in_rFilenameList)
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"git lfs lock files...");
    for (auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        const bool bSuccess = RunCommand("lfs lock \"" + filenameStr + "\"", std::vector<std::string>());
        if (!bSuccess)
        {
            return;
        }
    }
}

void WWiseGit::GitLfsUnlock(const StringList& in_rFilenameList)
{
    ProgressDialog progress(m_pSourceControlUtilities->GetProgressDialog(), L"git unstage files...");
    for (auto pos = in_rFilenameList.GetHeadPosition(); pos; )
    {
        const auto& filename = in_rFilenameList.GetNext(pos);
        const auto& filenameStr = AsString(std::wstring(filename));
        const bool bSuccess = RunCommand("lfs unlock \"" + filenameStr + "\"", std::vector<std::string>());
        if (!bSuccess)
        {
            return;
        }
    }
}