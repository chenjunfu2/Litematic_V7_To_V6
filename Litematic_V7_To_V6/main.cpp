#include "LitematicFileConversion.h"
#include "conversion_core/LitematicConversion.h"
#include "platform/LaunchDetector.h"
#include "platform/Charset.h"

#include <util/CodeTimer.hpp>
#include <util/MyAssert.hpp>

#include <stdio.h>

template <typename T, typename... Args>
requires (std::is_same_v<std::invoke_result_t<T, Args...>, bool>)
bool CallFuncNoThrow(const T &tFunc, Args&&... args)
{
	try
	{
		return tFunc(std::forward<Args>(args)...);
	}
	catch (const std::exception &e)
	{
		fprintf(stderr, "Catch Error: [%s]\n", e.what());
		return false;
	}
	catch (...)
	{
		fprintf(stderr, "Catch Unknown Error!\n");
		return false;
	}
}

void VersionInfo(void)
{
	printf("Litematica_V7_To_V6 %s (%s)\n", GetToolVersion().data(), GetToolCommitHash().data());
}

void HeaderInfo(void)
{
	printf("Litematica_V7_To_V6 %s (%.7s)\nCopyright (C) 2026 chenjunfu2\n\n",
		GetToolVersion().data(), GetToolCommitHash().data());
}

void HelpInfo(void)
{
	HeaderInfo();
	printf(
R"(Offline downgrade tool for Litematica schematics.
Convert V7 schematics (Minecraft 1.20.5+) to V6 (Minecraft 1.20.4-).

Usage:
  Litematic_V7_To_V6 [options] <file> [file ...]
  Litematic_V7_To_V6 --help
  Litematic_V7_To_V6 --version

Options (must precede all input files):
  --help       Show this help and exit.
  --version    Show version and commit hash and exit.
)"
#ifdef _WIN32
R"(  --nopause    Do not wait for a key press after completion (Windows only).
)"
#endif // _WIN32
R"(
Each input is converted separately. Output is written next to its input:
  <name>_V6_[<timestamp_ms>].litematic
The input file is never modified, and no existing file is overwritten.
If an output name is taken, a new timestamp is tried (up to 10 times).

Exit status:
  0  Success, or --help / --version.
  1  Invalid arguments, or one or more files failed to convert.
)");
}

#ifdef _WIN32
std::string_view GetArgvView(wchar_t *argv)
{
	static std::string cache;
	cache = ConvertWcharToUtf8(argv);
	return cache;
}
#else
std::string_view GetArgvView(char *argv)
{
	return argv;
}
#endif // _WIN32

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[])
#else
int main(int argc, char *argv[])
#endif // _WIN32
{
#ifdef _WIN32
	SetConsoleCRTUTF8();
#endif // _WIN32

	MyAssert(argc != 0, "WTF??? why argc is zero?");
	if (argc == 1)
	{
		HelpInfo();
#ifdef _WIN32
		if (OwnsConsoleAlone())
		{
			putchar('\n');
			Pause();
		}
#endif // !_WIN32
		return 0;
	}

	//特殊命令行仅允许在开头连续出现，否则识别为文件
#ifdef _WIN32
	bool bNoPause = false;
#endif // _WIN32

	int iBegin = 1;
	for (; iBegin < argc; ++iBegin)
	{
		std::string_view cur = GetArgvView(argv[iBegin]);
		if (cur.size() <= 2 || !cur.starts_with("--"))//--xxx至少3长度
		{
			break;//当前为非命令，视为文件
		}

		switch (cur[2])
		{
#ifdef _WIN32
		case 'n':
			{
				if (cur != "--nopause")//win only, unix remove
				{
					goto UnknownArg;
				}

				if (bNoPause == true)
				{
					goto RepeatedArg;
				}

				//succ
				bNoPause = true;
			}
			break;
#endif // _WIN32
		case 'v':
			{
				if (cur != "--version")//不再接受文件
				{
					goto UnknownArg;
				}

				VersionInfo();
				return 0;
			}
			break;
		case 'h':
			{
				if (cur != "--help")//不再接受文件
				{
					goto UnknownArg;
				}

				HelpInfo();
				return 0;
			}
			break;
		default:
		UnknownArg:
			fprintf(stderr, "Unknown arg: %s\n", cur.data());
			return 1;
			break;
		RepeatedArg:
			fprintf(stderr, "Repeated arg: %s\n", cur.data());
			return 1;
			break;
		}
	}

	HeaderInfo();
	printf("Get [%d] File(s)\n", argc - iBegin);

	int iSuccess = 0;
	CodeTimer t;
	for (int i = iBegin; i < argc; ++i)
	{
		auto svCurArgv = GetArgvView(argv[i]);
		printf("\n[%d]: [%.*s]\n", i - iBegin + 1, (unsigned int)svCurArgv.size(), svCurArgv.data());
		t.Start();
		iSuccess += (int)CallFuncNoThrow(ConvertLitematicFile_V7_To_V6, argv[i]);
		t.Stop();
		t.PrintElapsed("Use Time: [", "]\n");
	}

	int iTotal = argc - iBegin;
	int iFail = argc - iBegin - iSuccess;

	printf("\nTotal: [%d], Success: [%d], Fail: [%d]\n", iTotal, iSuccess, iFail);

#ifdef _WIN32
	if (OwnsConsoleAlone() && !bNoPause)//必须从文件资源管理器启动并且没有禁用pause
	{
		putchar('\n');
		Pause();
	}
#endif

	return iFail != 0;//fail if 0 -> 0, else -> 1
}
