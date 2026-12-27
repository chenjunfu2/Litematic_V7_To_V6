#ifdef _WIN32
#include <Windows.h>
#include <util/Windows_ANSI.hpp>
#include <locale.h>


void SetConsoleCRTUTF8(void) noexcept
{
	(void)SetConsoleOutputCP(CP_UTF8);// 输出：控制台按 UTF-8 解码
	(void)SetConsoleCP(CP_UTF8);// 输入：控制台按 UTF-8 编码（若用窄输入）
	(void)setlocale(LC_ALL, ".UTF-8");// CRT 内部窄字符串按 UTF-8 解析
}

// wchar_t → char (ANSI)
std::string ConvertWcharToAnsi(std::wstring_view input)
{
	std::string ret;
	auto succ = ConvertUtf16ToAnsi<wchar_t, char>(input, ret);
	return succ == 0 ? ret : GetCharsetErrorMessage(succ);
}

// wchar_t → char (UTF-8)
std::string ConvertWcharToUtf8(std::wstring_view input)
{
	std::string ret;
	auto succ = ConvertUtf16ToUtf8<wchar_t, char>(input, ret);
	return succ == 0 ? ret : GetCharsetErrorMessage(succ);
}

// char (UTF-8) → char (ANSI)
std::string ConvertUtf8ToAnsi(std::string_view input)
{
	std::string ret;
	auto succ = ConvertUtf8ToAnsi<char, char>(input, ret);
	return succ == 0 ? ret : GetCharsetErrorMessage(succ);
}

// char (ANSI) → char (UTF-8)
std::string ConvertAnsiToUtf8(std::string_view input)
{
	std::string ret;
	auto succ = ConvertAnsiToUtf8<char, char>(input, ret);
	return succ == 0 ? ret : GetCharsetErrorMessage(succ);
}

#endif // _WIN32