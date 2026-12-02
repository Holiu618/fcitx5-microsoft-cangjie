#include "core/cangjie_table.h"

#include "core/wildcard.h"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <sstream>
#include <unordered_set>
#include <utility>

namespace microsoft_cangjie {

namespace {

enum class Section { Other, RadicalLabels, Table };

class UniqueCollector {
  public:
    void add(const std::vector<std::string> &words) {
        for (const auto &w : words) {
            if (seen_.insert(w).second) {
                result_.push_back(w);
            }
        }
    }
    std::vector<std::string> take() { return std::move(result_); }

  private:
    std::unordered_set<std::string> seen_;
    std::vector<std::string> result_;
};

int parseFrequency(std::string_view text) {
    int value = 0;
    std::from_chars(text.data(), text.data() + text.size(), value);
    return value;
}

} // namespace

bool CangjieTable::loadFromFile(const std::string &path) {
    entries_.clear();
    wordCodes_.clear();
    radicalLabels_.clear();

    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        return false;
    }
    entries_.clear();
    radicalLabels_.clear();

    std::map<std::string, std::vector<Entry>, std::less<>> raw;
    Section section = Section::Other;
    std::string line;

    while (std::getline(ifs, line)) {
        if (line.empty() || line.rfind("###", 0) == 0) {
            continue;
        }
        if (line == "BEGIN_CHAR_PROMPTS_DEFINITION") {
            section = Section::RadicalLabels;
            continue;
        }
        if (line == "BEGIN_TABLE") {
            section = Section::Table;
            continue;
        }
        if (line == "END_TABLE") {
            break;
        }
        if (line.rfind("BEGIN_", 0) == 0 || line.rfind("END_", 0) == 0) {
            section = Section::Other;
            continue;
        }

        if (section == Section::RadicalLabels) {
            std::istringstream iss(line);
            char key;
            std::string label;
            if (iss >> key >> label) {
                radicalLabels_[key] = std::move(label);
            }
        } else if (section == Section::Table) {
            // code\tchar[\tfreq]
            const auto tab1 = line.find('\t');
            if (tab1 == std::string::npos) {
                continue;
            }
            const auto tab2 = line.find('\t', tab1 + 1);
            Entry entry;
            if (tab2 == std::string::npos) {
                entry.word = line.substr(tab1 + 1);
            } else {
                entry.word = line.substr(tab1 + 1, tab2 - tab1 - 1);
                entry.frequency =
                    parseFrequency(std::string_view(line).substr(tab2 + 1));
            }
            raw[line.substr(0, tab1)].push_back(std::move(entry));
        }
    }

    // frequency
    for (auto &[code, items] : raw) {
        std::stable_sort(items.begin(), items.end(),
                         [](const Entry &a, const Entry &b) {
                             return a.frequency > b.frequency;
                         });
        Words words;
        words.reserve(items.size());
        for (auto &item : items) {
            wordCodes_[item.word].push_back(code);
            words.push_back(std::move(item.word));
        }
        entries_.emplace_hint(entries_.end(), code, std::move(words));
    }

    for (auto &[word, codes] : wordCodes_) {
        std::stable_sort(codes.begin(), codes.end(),
                         [](const std::string &a, const std::string &b) {
                             return a.size() < b.size();
                         });
    }

    return !entries_.empty();
}

std::string CangjieTable::codeFor(std::string_view word,
                                  std::string_view keys) const {
    const auto it = wordCodes_.find(word);
    if (it == wordCodes_.end()) {
        return {};
    }
    const auto &codes = it->second;

    if (keys.find(kWildcard) != std::string_view::npos) {
        for (const auto &code : codes) {
            if (wildcardMatch(keys, code)) {
                return code;
            }
        }
        return codes.front();
    }

    for (auto k = keys; !k.empty(); k.remove_suffix(1)) {
        for (const auto &code : codes) {
            if (std::string_view(code).substr(0, k.size()) == k) {
                return code;
            }
        }
    }
    return codes.front();
}

std::vector<std::string> CangjieTable::lookup(std::string_view keys) const {
    if (keys.empty()) {
        return {};
    }
    // wildcard
    if (keys.find(kWildcard) != std::string_view::npos) {
        return lookupWildcard(keys);
    }
    // code
    if (auto it = entries_.find(keys);
        it != entries_.end() && !it->second.empty()) {
        return it->second;
    }
    // guess
    return lookupPrefix(keys);
}

std::vector<std::string>
CangjieTable::lookupTolerant(std::string_view keys) const {
    auto result = lookup(keys);
    // looop while found charater or only one charater
    while (result.empty() && keys.size() > 1 && keys.back() != kWildcard) {
        keys.remove_suffix(1);
        result = lookup(keys);
    }
    return result;
}

bool CangjieTable::hasExact(std::string_view keys) const {
    if (keys.empty()) {
        return false;
    }
    if (keys.find(kWildcard) != std::string_view::npos) {
        return !lookupWildcard(keys).empty();
    }
    const auto it = entries_.find(keys);
    return it != entries_.end() && !it->second.empty();
}

std::string CangjieTable::composeDisplay(std::string_view keys) const {
    std::string result;
    for (char c : keys) {
        // save origin charater if not label found
        // only just for * mark btw
        if (auto it = radicalLabels_.find(c); it != radicalLabels_.end()) {
            result += it->second;
        } else {
            result.push_back(c);
        }
    }
    return result;
}

CangjieTable::Words
CangjieTable::lookupWildcard(std::string_view pattern) const {
    UniqueCollector collector;
    for (const auto &[code, words] : entries_) {
        if (wildcardMatch(pattern, code)) {
            collector.add(words);
        }
    }
    return collector.take();
}

CangjieTable::Words CangjieTable::lookupPrefix(std::string_view prefix) const {
    UniqueCollector collector;
    for (auto it = entries_.lower_bound(prefix);
         it != entries_.end() &&
         std::string_view(it->first).substr(0, prefix.size()) == prefix;
         ++it) {
        collector.add(it->second);
    }
    return collector.take();
}

} // namespace microsoft_cangjie
