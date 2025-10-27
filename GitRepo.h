#pragma once

#include <string>
#include <functional>

enum class GitIndexStatus: unsigned int
{
	// X in Git Status short-format https://git-scm.com/docs/git-status#_short_format
	GIS_UNKNOWN,		// unknown git status // TODO: no merge status right now
	GIS_COPY,			// C
	GIS_DELETED,		// D
	GIS_IGNORE,			// !
	GIS_MODIFIED,		// M
	GIS_NEWADD,			// A
	GIS_RENAME,			// R
	GIS_TYPE_CHANGED,	// T
	GIS_UNTRACKED,		// ?
	GIS_NONE,                    
};

enum class GitWorktreeStatus: unsigned int
{
	// Y in Git Status short-format
	GWS_UNKNOWN,
	GWS_COPY,			// C
	GWS_DELETED,		// D
	GWS_IGNORE,			// !
	GWS_MODIFIED,		// M
	GWS_NEWADD,			// A
	GWS_RENAME,			// R
	GWS_TYPE_CHANGED,	// T
	GWS_UNTRACKED,		// ?
	GWS_NONE,

};

struct GitStatus
{
	GitIndexStatus indexStatus;
	GitWorktreeStatus workStatus;
};

class GitRepo
{
public:
	static GitStatus GetGitStatusFromStr(const std::string& str);
	static GitIndexStatus GetGitIndexStatusFromChar(char c);
	static GitWorktreeStatus GetGitWorktreeStatusFromChar(char c);
public:
	GitRepo(std::string path);

	bool SetRepoRootPath(std::string path);
	bool IsFileInRepo(const std::string& filePath) const;
	std::string GetRepoRootPath() const;
	std::string GetRepoUserName() const;

	bool IsValidGitRepo();

	bool RunCommand(std::string command, std::vector<std::string>& result, std::vector<std::string>& errors);

	bool GetFileGitStatus(const std::string& filePath, GitStatus& gitStatus, std::vector<std::string>& errors);
	bool GetFileLfsLockUser(const std::string& filePath, std::string& lfsLockUser, std::vector<std::string>& errors);
	bool IsFileChangedOnServer(const std::string& filePath, std::vector<std::string>& errors);

	bool RefreshGitLFSLocks(std::vector<std::string>& errors);

private:
	std::string m_sRepoRootPath;
	std::string m_sRepoUserName;
};