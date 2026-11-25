#pragma once

#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <string>
#include <unordered_map>

namespace microsoft_cangjie {

class FullwidthPunctuation {
  public:
    FullwidthPunctuation();

    const std::string *find(const fcitx::Key &key) const;

  private:
    std::unordered_map<fcitx::KeySym, std::string> ctrl_;
    std::unordered_map<fcitx::KeySym, std::string> ctrlShift_;
};

} // namespace microsoft_cangjie
