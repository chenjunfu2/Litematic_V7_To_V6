#pragma once

#include <filesystem>
#include <string>

bool ConvertLitematicFile_V7_To_V6(const std::filesystem::path &pathV7File);

std::string_view GetToolVersion(void) noexcept;
std::string_view GetToolCommitHash(void) noexcept;
std::string_view GetToolVersionInfo(void) noexcept;
