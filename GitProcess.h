#pragma once

#include "pch.h"

#include <string>
#include <vector>

class GitProcess
{
protected:
	GitProcess();
	~GitProcess();
	static GitProcess* singleton;
public:
	GitProcess(GitProcess& other) = delete;
	void operator=(const GitProcess& other) = delete;

	static GitProcess* GetInstance();

	bool RunCommand(
		std::string command,
		std::vector<std::string>& results,
		std::vector<std::string>& errorMsgs
	);

	bool RunCommand(
		std::string repo,
		std::string command,
		std::vector<std::string>& results,
		std::vector<std::string>& errorMsgs
	);

private:
	std::vector<std::string> ReadFromHandle(HANDLE output, const bool bUseFilter = false) const;

private:
	TCHAR* gitExePath;
};