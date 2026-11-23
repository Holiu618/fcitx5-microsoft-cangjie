#pragma once

#include <string_view>

namespace microsoft_cangjie {

bool wildcardMatch(std::string_view pattern, std::string_view text);

} // namespace microsoft_cangjie
