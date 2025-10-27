#include "pch.h"
#include "../GitProcess.h"
#if _DEBUG
#include "CppUnitTest.h"
#endif
#include <fstream>
#include <filesystem>

#if _DEBUG
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
#endif

#if _DEBUG
namespace WWiseGitPluginTest
{
	TEST_CLASS(GitProcessTest)
	{
	public:
		TEST_CLASS_INITIALIZE(GitProcessTestInit)
		{
			Logger::WriteMessage("In Class Init");
		}

		TEST_CLASS_CLEANUP(GitProcessTestCleanup)
		{
			Logger::WriteMessage("In Class Cleanup");
		}

		GitProcessTest()
		{
			// create a test git repository
			testGitRepoPath = std::filesystem::current_path() / "test_git_repo";
			std::filesystem::create_directory(testGitRepoPath);
		}

		~GitProcessTest()
		{
			// delete the test git repository
			std::filesystem::remove_all(testGitRepoPath);
		}

		TEST_METHOD_INITIALIZE(TestCaseInit)
		{
			// init the test git repository
			RunCommand("init");
		}

		TEST_METHOD_CLEANUP(TestCaseCleanup)
		{
			// cleanup the test git repository
			std::filesystem::remove_all(testGitRepoPath / "*");
		}

		TEST_METHOD(VERSION_COMMAND)
		{
			auto result = RunCommand("version");
			Assert::AreEqual("git version", result.substr(0, 11).c_str());
		}

		TEST_METHOD(STATUS_COMMAND_NEW_FILE)
		{
			std::ofstream(testGitRepoPath / "test.txt");
			auto result = RunCommand("status  --porcelain");
			Assert::AreEqual("?? test.txt", result.c_str());
		}

		TEST_METHOD(STATUS_COMMAND_STAGED_FILE)
		{
			std::ofstream(testGitRepoPath / "test.txt");
			RunCommand("add test.txt");
			auto result = RunCommand("status  --porcelain");
			Assert::AreEqual("A  test.txt", result.c_str());
		}

		TEST_METHOD(STATUS_COMMAND_NEW_MODIFIED_FILE)
		{
			auto testFile = testGitRepoPath / "test.txt";
			std::ofstream(testFile.string());
			RunCommand("add test.txt");
			std::ofstream(testFile).put('a');
			auto result = RunCommand("status  --porcelain");
			Assert::AreEqual("AM test.txt", result.c_str());
		}

		TEST_METHOD(STATUS_COMMAND_MODIFIED_FILE)
		{
			auto testFile = testGitRepoPath / "test.txt";
			std::ofstream(testFile.string());
			RunCommand("add test.txt");
			RunCommand("commit -m \"test commit 1\"");
			std::ofstream(testFile).put('a');
			auto result = RunCommand("status  --porcelain");
			Assert::AreEqual(" M test.txt", result.c_str());
			RunCommand("add test.txt");
			result = RunCommand("status  --porcelain");
			Assert::AreEqual("M  test.txt", result.c_str());
			std::ofstream(testFile).put('b');
			result = RunCommand("status  --porcelain");
			Assert::AreEqual("MM test.txt", result.c_str());
		}

		TEST_METHOD(STATUS_COMMAND_DELETE_FILE)
		{
			auto testFile = testGitRepoPath / "test.txt";
			std::ofstream(testFile.string());
			RunCommand("add test.txt");
			std::filesystem::remove(testFile);
			auto result = RunCommand("status  --porcelain");
			Assert::AreEqual("AD test.txt", result.c_str());
			RunCommand("commit -m \"test commit 1\"");
			result = RunCommand("status  --porcelain");
			Assert::AreEqual(" D test.txt", result.c_str());
			std::ofstream(testFile).put('a');
			RunCommand("add test.txt");
			std::filesystem::remove(testFile);
			result = RunCommand("status  --porcelain");
			Assert::AreEqual("MD test.txt", result.c_str());
		}

		TEST_METHOD(CHECK_REPO_PATH)
		{
			auto result = RunCommand("rev-parse --show-toplevel");
			Assert::IsTrue(std::filesystem::equivalent(testGitRepoPath, std::filesystem::path(result)));
		}

	private:
		std::string RunCommand(std::string gitCommand)
		{
			std::string fullCommand = "git -C \"" + testGitRepoPath.string() + "\" " + gitCommand;
			std::vector<std::string> result, errors;
			auto success = GitProcess::GetInstance()->RunCommand(fullCommand, result, errors);
			Assert::IsTrue(success);
			return result.size() > 0 ? result[0] : "";
		}

	private:
		std::filesystem::path testGitRepoPath;
	};
}

#endif //DEBUG