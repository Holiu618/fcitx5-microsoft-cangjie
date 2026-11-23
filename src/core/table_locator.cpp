#include "core/table_locator.h"

#include <cstdlib>
#include <system_error>
#include <vector>

namespace microsoft_cangjie {

namespace fs = std::filesystem;

namespace {

const char *nonEmptyEnv(const char *name) {
    const char *value = std::getenv(name);
    return (value && *value) ? value : nullptr;
}

} // namespace

std::optional<fs::path> locateTableFile(std::string_view installedDataDir) {
    const fs::path relative = fs::path(kDataSubdir) / kTableFileName;
    std::vector<fs::path> candidates;

    // $XDG_DATA_HOME/<kDataSubdir>/<kTableFileName>
    // -> $HOME/.local/share/<kDataSubdir>/<kTableFileName>
    // -> $XDG_DATA_DIRS : + <kDataSubdir>/<kTableFileName>
    // -> <installedDataDir>/<kTableFileName>

    if (const char *dataHome = nonEmptyEnv("XDG_DATA_HOME")) {
        candidates.push_back(fs::path(dataHome) / relative);
    } else if (const char *home = nonEmptyEnv("HOME")) {
        candidates.push_back(fs::path(home) / ".local/share" / relative);
    }

    if (const char *dataDirs = nonEmptyEnv("XDG_DATA_DIRS")) {
        std::string_view rest = dataDirs;
        while (!rest.empty()) {
            const auto colon = rest.find(':');
            const auto dir = rest.substr(0, colon);
            if (!dir.empty()) {
                candidates.push_back(fs::path(dir) / relative);
            }
            if (colon == std::string_view::npos) {
                break;
            }
            rest.remove_prefix(colon + 1);
        }
    }

    if (!installedDataDir.empty()) {
        candidates.push_back(fs::path(installedDataDir) / kTableFileName);
    }

    for (const auto &path : candidates) {
        std::error_code ec;
        if (fs::is_regular_file(path, ec)) {
            return path;
        }
    }
    return std::nullopt;
}

} // namespace microsoft_cangjie
