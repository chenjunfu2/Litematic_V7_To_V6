#pragma once

#include <Windows.h>
#include <exception>
#include <stdint.h>
#include <limits.h>
#include <string>
#include <string_view>

static_assert(sizeof(uint32_t) == sizeof(DWORD));

template<typename U16T = wchar_t, typename ANSIT = char>
requires(sizeof(U16T) == sizeof(wchar_t) && sizeof(ANSIT) == sizeof(char))
 uint32_t ConvertUtf16ToAnsi(const std::basic_string_view<U16T> &u16String, std::basic_string<ANSIT> &ansiString)
{
	if (u16String.empty())
	{
		ansiString = {};//返回空字符串
		return 0;
	}

	if (u16String.size() > (size_t)INT_MAX)
	{
		ansiString = {};
		return ERROR_INVALID_PARAMETER;
	}

	const DWORD flags =
		(GetACP() == CP_UTF8)
			? WC_ERR_INVALID_CHARS
			: WC_NO_BEST_FIT_CHARS;

	// 获取转换后所需的缓冲区大小（包括终止符）
	const int lengthNeeded = WideCharToMultiByte(//注意此函数u16接受字符数，而u8接受字节数
		CP_ACP,                // 使用当前ANSI代码页
		flags,
		(wchar_t*)u16String.data(),//static_assert保证底层大小相同
		(int)u16String.size(),//主动传入大小，则转换结果不包含\0
		NULL,
		0,
		NULL,
		NULL
	);

	if (lengthNeeded == 0)
	{
		//ERROR_INSUFFICIENT_BUFFER//。 提供的缓冲区大小不够大，或者错误地设置为 NULL。
		//ERROR_INVALID_FLAGS//。 为标志提供的值无效。
		//ERROR_INVALID_PARAMETER//。 任何参数值都无效。
		//ERROR_NO_UNICODE_TRANSLATION//。 在字符串中发现无效的 Unicode。
		ansiString = {};
		return (uint32_t)GetLastError();
	}

	//预分配大小
	ansiString.resize(lengthNeeded);

	// 执行实际转换
	int convertedSize = WideCharToMultiByte(
		CP_ACP,
		flags,
		(wchar_t *)u16String.data(),
		(int)u16String.size(),
		(char *)ansiString.data(),
		lengthNeeded,
		NULL,
		NULL
	);

	if (convertedSize == 0)
	{
		ansiString = {};
		return (uint32_t)GetLastError();
	}

	if (convertedSize != lengthNeeded)
	{
		ansiString = {};
		return ERROR_INVALID_DATA;
	}

	return 0;
}

template<typename U16T = wchar_t, typename U8T = char>
requires(sizeof(U16T) == sizeof(wchar_t) && sizeof(U8T) == sizeof(char))
uint32_t ConvertUtf16ToUtf8(const std::basic_string_view<U16T> &u16String, std::basic_string<U8T> &u8String)
{
	if (u16String.empty())
	{
		u8String = {};//返回空字符串
		return 0;
	}

	if (u16String.size() > (size_t)INT_MAX)
	{
		u8String = {};
		return ERROR_INVALID_PARAMETER;
	}

	// 获取转换后所需的缓冲区大小（包括终止符）
	const int lengthNeeded = WideCharToMultiByte(//注意此函数u16接受字符数，而u8接受字节数
		CP_UTF8,                // 使用CP_UTF8代码页
		WC_ERR_INVALID_CHARS,  // 替换无法直接映射的字符
		(wchar_t *)u16String.data(),//static_assert保证底层大小相同
		(int)u16String.size(),//主动传入大小，则转换结果不包含\0
		NULL,
		0,
		NULL,
		NULL
	);

	if (lengthNeeded == 0)
	{
		//ERROR_INSUFFICIENT_BUFFER//。 提供的缓冲区大小不够大，或者错误地设置为 NULL。
		//ERROR_INVALID_FLAGS//。 为标志提供的值无效。
		//ERROR_INVALID_PARAMETER//。 任何参数值都无效。
		//ERROR_NO_UNICODE_TRANSLATION//。 在字符串中发现无效的 Unicode。
		u8String = {};
		return (uint32_t)GetLastError();
	}

	//预分配大小
	u8String.resize(lengthNeeded);

	// 执行实际转换
	int convertedSize = WideCharToMultiByte(
		CP_UTF8,
		WC_ERR_INVALID_CHARS,
		(wchar_t *)u16String.data(),
		(int)u16String.size(),
		(char *)u8String.data(),
		lengthNeeded,
		NULL,
		NULL
	);

	if (convertedSize == 0)
	{
		u8String = {};
		return (uint32_t)GetLastError();
	}

	if (convertedSize != lengthNeeded)
	{
		u8String = {};
		return ERROR_INVALID_DATA;
	}

	return 0;
}

template<typename U8T = char8_t, typename ANSIT = char>
requires(sizeof(U8T) == sizeof(ANSIT) && sizeof(U8T) == sizeof(char))
uint32_t ConvertUtf8ToAnsi(const std::basic_string_view<U8T> &u8String, std::basic_string<ANSIT> &ansiString)
{
	if (u8String.empty())
	{
		ansiString = {};
		return 0;
	}

	if (u8String.size() > (size_t)INT_MAX)
	{
		ansiString = {};
		return ERROR_INVALID_PARAMETER;
	}

	// UTF-8 -> UTF-16
	const int lengthNeeded = MultiByteToWideChar(
		CP_UTF8,
		MB_ERR_INVALID_CHARS,
		(char *)u8String.data(),
		(int)u8String.size(),
		NULL,
		0
	);

	if (lengthNeeded == 0)
	{
		ansiString = {};
		return (uint32_t)GetLastError();
	}

	std::basic_string<wchar_t> utf16Str;
	utf16Str.resize(lengthNeeded);

	int convertedSize = MultiByteToWideChar(
		CP_UTF8,
		MB_ERR_INVALID_CHARS,
		(char *)u8String.data(),
		(int)u8String.size(),
		(wchar_t *)utf16Str.data(),
		lengthNeeded
	);

	if (convertedSize == 0)
	{
		ansiString = {};
		return (uint32_t)GetLastError();
	}

	if (convertedSize != lengthNeeded)
	{
		ansiString = {};
		return ERROR_INVALID_DATA;
	}

	// UTF-16 -> ANSI
	return ConvertUtf16ToAnsi<wchar_t, ANSIT>(utf16Str, ansiString);
}

template<typename ANSIT = char, typename U8T = char8_t>
requires(sizeof(U8T) == sizeof(ANSIT) && sizeof(U8T) == sizeof(char))
uint32_t ConvertAnsiToUtf8(const std::basic_string_view<ANSIT> &ansiString, std::basic_string<U8T> &u8String)
{
	if (ansiString.empty())
	{
		u8String = {};
		return 0;
	}

	if (ansiString.size() > (size_t)INT_MAX)
	{
		u8String = {};
		return ERROR_INVALID_PARAMETER;
	}

	// ANSI -> UTF-16
	const int lengthNeeded = MultiByteToWideChar(
		CP_ACP,
		0,
		(char *)ansiString.data(),
		(int)ansiString.size(),
		NULL,
		0
	);

	if (lengthNeeded == 0)
	{
		u8String = {};
		return (uint32_t)GetLastError();
	}

	std::basic_string<wchar_t> utf16Str;
	utf16Str.resize(lengthNeeded);

	int convertedSize = MultiByteToWideChar(
		CP_ACP,
		0,
		(char *)ansiString.data(),
		(int)ansiString.size(),
		(wchar_t *)utf16Str.data(),
		lengthNeeded
	);

	if (convertedSize == 0)
	{
		u8String = {};
		return (uint32_t)GetLastError();
	}

	if (convertedSize != lengthNeeded)
	{
		u8String = {};
		return ERROR_INVALID_DATA;
	}

	// UTF-16 -> UTF-8
	return ConvertUtf16ToUtf8<wchar_t, U8T>(utf16Str, u8String);
}

//return char type u8 string
inline std::string GetCharsetErrorMessage(uint32_t errorCode)
{
	if (errorCode == 0)
	{
		return {};
	}

	wchar_t *buffer = nullptr;

	const DWORD length = FormatMessageW(
		FORMAT_MESSAGE_ALLOCATE_BUFFER |
		FORMAT_MESSAGE_FROM_SYSTEM |
		FORMAT_MESSAGE_IGNORE_INSERTS,
		nullptr,
		errorCode,
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		reinterpret_cast<wchar_t *>(&buffer),
		0,
		nullptr
	);

	if (!length || !buffer)
	{
		return "Unknown system error code: " + std::to_string(errorCode);
	}

	const int required = WideCharToMultiByte(
		CP_UTF8,
		MB_ERR_INVALID_CHARS,
		buffer,
		static_cast<int>(length),
		nullptr,
		0,
		nullptr,
		nullptr
	);

	if (!required)
	{
		const DWORD error = GetLastError();
		LocalFree(buffer);
		return std::string{ "Failed to format error message: WideCharToMultiByte fail with error code " } + std::to_string(error);
	}

	std::string result;
	try
	{
		result.resize(required);
	}
	catch (std::exception &e)
	{
		LocalFree(buffer);
		return std::string{ "Failed to allocate error message: " } + e.what();
	}
	catch (...)
	{
		LocalFree(buffer);
		return "Failed to allocate error message: Unknown error";
	}

	const int converted = WideCharToMultiByte(
		CP_UTF8,
		MB_ERR_INVALID_CHARS,
		buffer,
		static_cast<int>(length),
		result.data(),
		required,
		nullptr,
		nullptr
	);

	if (!converted)
	{
		const DWORD error = GetLastError();
		LocalFree(buffer);
		return std::string{ "Failed to convert error message to UTF-8: WideCharToMultiByte fail with error code " } + std::to_string(error);
	}

	if (converted != required)
	{
		LocalFree(buffer);
		return "Failed to convert error message to UTF-8: converted != required";
	}

	LocalFree(buffer);

	//去末尾换行
	while (!result.empty() && (result.back() == '\n' || result.back() == '\r'))
	{
		result.pop_back();
	}

	return result;
}
