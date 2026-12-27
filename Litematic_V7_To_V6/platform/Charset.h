#pragma once

#ifdef _WIN32

#include <string>
#include <string_view>

void SetConsoleCRTUTF8(void) noexcept;

std::string ConvertWcharToAnsi(std::wstring_view input);

std::string ConvertWcharToUtf8(std::wstring_view input);

std::string ConvertUtf8ToAnsi(std::string_view input);

std::string ConvertAnsiToUtf8(std::string_view input);

#endif // _WIN32
