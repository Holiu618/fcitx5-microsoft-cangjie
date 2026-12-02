#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace microsoft_cangjie {

class CangjieTable {
  public:
    static constexpr char kWildcard = '*';

    bool hasExact(std::string_view keys) const;
    bool loadFromFile(const std::string &path);
    bool empty() const { return entries_.empty(); }
    std::size_t codeCount() const { return entries_.size(); }

    std::vector<std::string>
    lookup(std::string_view keys) const; // microsoft cangjie *

    std::vector<std::string>
    lookupTolerant(std::string_view keys) const; // microsoft has thier tolerant
                                                 // code Ex. 竹人山山X -> "微"

    std::string composeDisplay(std::string_view keys) const;

    std::string codeFor(std::string_view word, std::string_view keys)
        const; // microsoft cangjie show code when wildcard or tolerant

  private:
    struct Entry {
        std::string word;
        int frequency = 0;
    };
    using Words = std::vector<std::string>;

    Words lookupWildcard(std::string_view pattern) const;
    Words lookupPrefix(std::string_view prefix) const;

    std::map<std::string, Words, std::less<>> entries_;
    std::unordered_map<char, std::string> radicalLabels_;

    std::map<std::string, Words, std::less<>> wordCodes_;
};

} // namespace microsoft_cangjie
