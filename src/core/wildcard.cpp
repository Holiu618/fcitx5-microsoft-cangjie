#include "core/wildcard.h"

#include <cstddef>

namespace microsoft_cangjie {

bool wildcardMatch(std::string_view pattern, std::string_view text) {
    std::size_t p = 0;
    std::size_t t = 0;
    std::size_t starPos = std::string_view::npos;
    std::size_t starText = 0;

    while (t < text.size()) {
        if (p < pattern.size() && pattern[p] == text[t]) {
            ++p;
            ++t;
        } else if (p < pattern.size() && pattern[p] == '*') {
            starPos = p++;
            starText = t;
        } else if (starPos != std::string_view::npos) {
            p = starPos + 1;
            t = ++starText;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') {
        ++p;
    }
    return p == pattern.size();

    /*
     * 
     *  a*c
     *  abbc
     *  0 p2t1 x
     *  +1 t3p2 x
     *  +1 t3p2
     * */
}

} // namespace microsoft_cangjie
