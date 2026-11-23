#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

namespace microsoft_cangjie {

inline constexpr std::string_view kDataSubdir = "fcitx5/microsoft-cangjie";
inline constexpr std::string_view kTableFileName = "cangjie3.txt";

std::optional<std::filesystem::path>
locateTableFile(std::string_view installedDataDir = {});

} // namespace microsoft_cangjie
