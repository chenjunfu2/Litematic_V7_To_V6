#pragma once
#include <nbt_cpp/NBT_Node.hpp>
#include <string>
#include <string_view>

bool ConvertLitematicData_V7_To_V6(NBT_Type::Compound &cpdV7Input, NBT_Type::Compound &cpdV6Output, std::string &strErrorMessage);
std::string_view GetToolVersion(void) noexcept;
std::string_view GetToolCommitHash(void) noexcept;
std::string_view GetToolVersionInfo(void) noexcept;
