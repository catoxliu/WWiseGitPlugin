#include "pch.h"

#include "GitRepo.h"
#include "GitProcess.h"

#include <filesystem>

#include <rapidjson/document.h>

GitRepo::GitRepo(std::string path)
{
	SetRepoRootPath(path);
}

bool GitRepo::SetRepoRootPath(std::string path)
{
	std::filesystem::path fsPath(path);
	if(fsPath.is_absolute() && std::filesystem::exists(fsPath))
	{
		m_sRepoRootPath = std::filesystem::canonical(fsPath).string();
	}
	return IsValidGitRepo();
}

std::string GitRepo::GetRepoRootPath() const
{
	return m_sRepoRootPath;
}

std::string GitRepo::GetRepoUserName() const
{
	return m_sRepoUserName;
}

bool GitRepo::IsFileInRepo(const std::string& filePath) const
{
	std::filesystem::path fsPath(filePath);
	if(fsPath.is_absolute())
	{
		const auto& relativePath = std::filesystem::relative(fsPath, m_sRepoRootPath);
		return !relativePath.empty() && relativePath.native()[0] != '.';
	}
	return true;
}

bool GitRepo::IsValidGitRepo()
{
	std::vector<std::string> paths, errors;
	auto success = RunCommand("rev-parse --show-toplevel", paths, errors);
	if(!success || paths.empty())
	{
		return false;
	}

	if(paths[0] != m_sRepoRootPath)
	{
		m_sRepoRootPath = paths[0];
	}
	std::vector<std::string> userName;
	success = RunCommand("config user.name", userName, errors);
	if(success && !userName.empty())
	{
		m_sRepoUserName = userName[0];
	}
	return true;
}

bool GitRepo::RunCommand(
	std::string command,
	std::vector<std::string>& results,
	std::vector<std::string>& errors
)
{
	return GitProcess::GetInstance()->RunCommand(m_sRepoRootPath, command, results, errors);
}

bool GitRepo::GetFileGitStatus(
	const std::string& filePath,
	GitStatus& gitStatus,
	std::vector<std::string>& errors
)
{
	std::vector<std::string> results;
	bool bSuccess = RunCommand("status --porcelain \"" + filePath + "\"", results, errors);
	if(!bSuccess || (!results.empty() && results[0].size() < 2))
	{
		errors.insert(errors.end(), results.begin(), results.end());
		gitStatus.indexStatus = GitIndexStatus::GIS_UNKNOWN;
		gitStatus.workStatus = GitWorktreeStatus::GWS_UNKNOWN;
		return false;
	}
	if(results.empty() || results[0].empty())
	{
		gitStatus.indexStatus = GitIndexStatus::GIS_NONE;
		gitStatus.workStatus = GitWorktreeStatus::GWS_NONE;
		return bSuccess;
	}

	gitStatus.indexStatus = GetGitIndexStatusFromChar(results[0][0]);
	gitStatus.workStatus = GetGitWorktreeStatusFromChar(results[0][1]);
	
	return bSuccess;
}

GitStatus GitRepo::GetGitStatusFromStr(const std::string& str)
{
	GitStatus status;
	if(str.length() < 2)
	{
		status.indexStatus = GitIndexStatus::GIS_UNKNOWN;
		status.workStatus = GitWorktreeStatus::GWS_UNKNOWN;
		return status;
	}
	status.indexStatus = GetGitIndexStatusFromChar(str[0]);
	status.workStatus = GetGitWorktreeStatusFromChar(str[1]);
	return status;
}

GitIndexStatus GitRepo::GetGitIndexStatusFromChar(char c)
{
	switch(c)
	{
	case ' ':
		return GitIndexStatus::GIS_NONE;
	case 'C':
		return GitIndexStatus::GIS_COPY;
	case 'D':
		return GitIndexStatus::GIS_DELETED;
	case 'M':
		return GitIndexStatus::GIS_MODIFIED;
	case 'A':
		return GitIndexStatus::GIS_NEWADD;
	case 'R':
		return GitIndexStatus::GIS_RENAME;
	case 'T':
		return GitIndexStatus::GIS_TYPE_CHANGED;
	case '?':
		return GitIndexStatus::GIS_UNTRACKED;
	case '!':
		return GitIndexStatus::GIS_IGNORE;
	default:
		return GitIndexStatus::GIS_UNKNOWN;
	}
}

GitWorktreeStatus GitRepo::GetGitWorktreeStatusFromChar(char c)
{
	switch(c)
	{
	case ' ':
		return GitWorktreeStatus::GWS_NONE;
	case 'C':
		return GitWorktreeStatus::GWS_COPY;
	case 'D':
		return GitWorktreeStatus::GWS_DELETED;
	case 'M':
		return GitWorktreeStatus::GWS_MODIFIED;
	case 'A':
		return GitWorktreeStatus::GWS_NEWADD;
	case 'R':
		return GitWorktreeStatus::GWS_RENAME;
	case 'T':
		return GitWorktreeStatus::GWS_TYPE_CHANGED;
	case '?':
		return GitWorktreeStatus::GWS_UNTRACKED;
	case '!':
		return GitWorktreeStatus::GWS_IGNORE;
	default:
		return GitWorktreeStatus::GWS_UNKNOWN;
	}
}

bool GitRepo::GetFileLfsLockUser(
	const std::string& filePath,
	std::string& lfsLockUser,
	std::vector<std::string>& errors
)
{
	std::vector<std::string> results;
	std::filesystem::path path(filePath);
	if(std::filesystem::is_directory(path))
	{
		lfsLockUser.clear();
		return true;
	}
	bool bSuccess = RunCommand("lfs locks --json --local -p \"" + filePath + "\"", results, errors);
	if (!bSuccess)
	{
		errors.insert(errors.begin(), "Failed to check git lfs local: ");
		return false;
	}
	if (results.empty() || results[0].empty())
	{
		lfsLockUser.clear();
		return true;
	}
	rapidjson::Document doc;
	doc.Parse(results[0].c_str());
	if (doc.HasParseError())
	{
		errors.insert(errors.begin(), "Failed to parse git lfs json, error code: " + std::to_string(doc.GetParseError()));
		return false;
	}
	if (!doc.IsArray() || doc.Size() != 1 || !doc[0].IsObject())
	{
		lfsLockUser.clear();
		return true;
	}
	lfsLockUser = doc[0].GetObject()["owner"].GetObject()["name"].GetString();
	return true;
}

bool GitRepo::RefreshGitLFSLocks(std::vector<std::string>& errors)
{
	// lockcache.db file can be corrupted sometimes, it's better to just delete it before we do verify.
	const std::filesystem::path lockcacheDBPath = m_sRepoRootPath + "/.git/lfs/lockcache.db";
	if (std::filesystem::exists(lockcacheDBPath))
	{
		std::filesystem::remove(lockcacheDBPath);
	}
	return RunCommand("lfs locks --verify", std::vector<std::string>(), errors);
}

bool GitRepo::IsFileChangedOnServer(const std::string& filePath, std::vector<std::string>& errors)
{
	std::vector<std::string> results;
	bool bSuccess = RunCommand("diff --name-only --merge-base HEAD origin/main -- \"" + filePath + "\"", results, errors);
	if (!bSuccess)
	{
		errors.insert(errors.begin(), "Failed to check " + filePath + " status on server");
		return false;
	}
	errors.clear();
	return !results.empty();
}