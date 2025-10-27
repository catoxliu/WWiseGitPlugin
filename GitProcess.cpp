#include "pch.h"

#include "GitProcess.h"

#include <stdexcept>
#include <sstream>

#define BUFSIZE 4096

GitProcess* GitProcess::singleton = nullptr;

GitProcess* GitProcess::GetInstance()
{
	if(singleton == nullptr)
	{
		singleton = new GitProcess();
	}
	return singleton;
}

GitProcess::~GitProcess()
{
    
}

GitProcess::GitProcess()
{
	gitExePath = TEXT("C:\\Program Files\\Git\\bin\\git.exe");
}

bool GitProcess::RunCommand(
    std::string repo,
    std::string command,
    std::vector<std::string>& results,
    std::vector<std::string>& errorMsgs
)
{
    std::string fullCommand = "git -C \"" + repo + "\" " + command;
    return RunCommand(fullCommand, results, errorMsgs);
}

std::vector<std::string> GitProcess::ReadFromHandle(HANDLE output, const bool bUseFilter) const
{
    // Read output from the child process's pipe for STDOUT
    // and write to the parent process's pipe for STDOUT. 
    // Stop when there is no more data. 
    DWORD dwRead;
    CHAR chBuf[BUFSIZE];
    std::stringstream outputStream;
    for(;;)
    {
        bool bSuccess = ReadFile(output, chBuf, BUFSIZE, &dwRead, NULL);
        if(!bSuccess || dwRead == 0) break;
        outputStream.write(chBuf, dwRead == BUFSIZE ? dwRead : dwRead - 1); // Remove the trailing \0
        memset(chBuf, 0, BUFSIZE);
    }
    CloseHandle(output);
    std::vector<std::string> result;
    std::string line;
    while(std::getline(outputStream, line))
    {
        if(line.empty())
        {
            continue;
        }

        if(!bUseFilter)
        {
            result.push_back(line);
            continue;
        }

        // some warnings are not errors
        // LF will be replaced by CRLF
        if(line.find("warning: ") == 0 && line.find("LF will be replaced by CRLF", 10) != std::string::npos)
        {
            continue;
        }

        result.push_back(line);
    }
    return result;
}

bool GitProcess::RunCommand(
    std::string command,
    std::vector<std::string>& results,
    std::vector<std::string>& errorMsgs
)
{
    BOOL bSuccess = FALSE;

    PROCESS_INFORMATION piProcInfo;
    // Set up members of the PROCESS_INFORMATION structure. 
    ZeroMemory(&piProcInfo, sizeof(PROCESS_INFORMATION));

    SECURITY_ATTRIBUTES saAttr;
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;

    HANDLE gitStdOutWr = NULL;
    HANDLE gitStdOutRd = NULL;
    HANDLE gitStdErrWr = NULL;
    HANDLE gitStdErrRd = NULL;
    // Create a pipe for the git process's STDOUT. 
    if(!CreatePipe(&gitStdOutRd, &gitStdOutWr, &saAttr, 0))
    {
        throw std::runtime_error("StdoutRd CreatePipe Failed!");
    }
    // Create a pipe for the git process's STDERR. 
    if(!CreatePipe(&gitStdErrRd, &gitStdErrWr, &saAttr, 0))
    {
        throw std::runtime_error("StdErrRd CreatePipe Failed!");
    }

    // Ensure the read handle to the pipe for STDOUT is not inherited.
    if(!SetHandleInformation(gitStdOutRd, HANDLE_FLAG_INHERIT, 0))
    {
        throw std::runtime_error("Stdout SetHandleInformation Failed!");
    }
    // Ensure the read handle to the pipe for STDERR is not inherited.
    if(!SetHandleInformation(gitStdErrRd, HANDLE_FLAG_INHERIT, 0))
    {
        throw std::runtime_error("Stderr SetHandleInformation Failed!");
    }

    // Set up members of the STARTUPINFO structure. 
    // This structure specifies the STDIN and STDOUT handles for redirection.
    STARTUPINFO siStartInfo;
    ZeroMemory(&siStartInfo, sizeof(STARTUPINFO));
    siStartInfo.cb = sizeof(STARTUPINFO);
    siStartInfo.hStdError = gitStdErrWr;
    siStartInfo.hStdOutput = gitStdOutWr;
    //siStartInfo.hStdInput = g_hChildStd_IN_Rd;
    siStartInfo.dwFlags |= STARTF_USESTDHANDLES;

    // Create the child process. 
    TCHAR* commandCSTR = _wcsdup(std::wstring(command.begin(), command.end()).c_str());
    
    bSuccess = CreateProcess(
        gitExePath,    // module name
        commandCSTR,   // command line 
        NULL,          // process security attributes 
        NULL,          // primary thread security attributes 
        TRUE,          // handles are inherited 
        CREATE_NO_WINDOW,// creation flags 
        NULL,          // use parent's environment 
        NULL,          // use parent's current directory 
        &siStartInfo,  // STARTUPINFO pointer 
        &piProcInfo    // receives PROCESS_INFORMATION 
    );  

    // If an error occurs, exit the application. 
    if(!bSuccess)
    {
        throw std::runtime_error("CreateProcess");
    }

    DWORD exitCode;
    {
        // Successfully created the process.  Wait for it to finish.
        WaitForSingleObject(piProcInfo.hProcess, INFINITE);

        // Get the exit code.
        const bool result = GetExitCodeProcess(piProcInfo.hProcess, &exitCode);

        if(!result)
        {
            errorMsgs.push_back("Cannot get GIT process exit code, please report this error!");
            return false;
        }

        // Close handles to the child process and its primary thread.
        // Some applications might keep these handles to monitor the status
        // of the child process, for example.
        CloseHandle(piProcInfo.hProcess);
        CloseHandle(piProcInfo.hThread);

        // Close handles to the stdin and stdout pipes no longer needed by the child process.
        // If they are not explicitly closed, there is no way to recognize that the child process has ended.
        CloseHandle(gitStdOutWr);
        CloseHandle(gitStdErrWr);
    }

    results = ReadFromHandle(gitStdOutRd);
    errorMsgs = ReadFromHandle(gitStdErrRd, true);

    if(errorMsgs.empty() && exitCode != 0)
    {
		errorMsgs.push_back("GIT process exited with code " + std::to_string(exitCode));
	}

    return exitCode == 0;
}