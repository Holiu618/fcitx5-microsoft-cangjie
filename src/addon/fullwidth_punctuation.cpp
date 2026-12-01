#include "addon/fullwidth_punctuation.h"
#include <fcitx-utils/log.h>

namespace microsoft_cangjie {

FullwidthPunctuation::FullwidthPunctuation() {
    // Ctrl + key
    ctrl_[FcitxKey_comma] = "，";
    ctrl_[FcitxKey_period] = "。";
    ctrl_[FcitxKey_slash] = "…";
    ctrl_[FcitxKey_bracketleft] = "【";
    ctrl_[FcitxKey_bracketright] = "】";
    ctrl_[FcitxKey_semicolon] = "；";
    ctrl_[FcitxKey_apostrophe] = "、";

    // Ctrl + Shift + key
    // Some linux desktop some keybind might conflict with this,
    ctrlShift_[FcitxKey_exclam] = "！";
    ctrlShift_[FcitxKey_parenleft] = "「";
    ctrlShift_[FcitxKey_parenright] = "」"; // win cj got no this key, idk why
    ctrlShift_[FcitxKey_less] = "《";
    ctrlShift_[FcitxKey_greater] = "》";
    ctrlShift_[FcitxKey_question] = "？";
    ctrlShift_[FcitxKey_braceleft] = "｛";
    ctrlShift_[FcitxKey_braceright] = "｝";
    ctrlShift_[FcitxKey_colon] = "：";
    ctrlShift_[FcitxKey_quotedbl] = "＂";
}

const std::string *FullwidthPunctuation::find(const fcitx::Key &key) const {
    const auto states = key.states();

    // FCITX_INFO() << "find: sym=" << key.sym()
    //              << " states=" << static_cast<uint32_t>(key.states());

    if (!states.test(fcitx::KeyState::Ctrl) ||
        states.test(fcitx::KeyState::Alt) ||
        states.test(fcitx::KeyState::Super)) {
        return nullptr;
    }

    if (auto it = ctrlShift_.find(key.sym()); it != ctrlShift_.end()) {
        return &it->second;
    }
    if (auto it = ctrl_.find(key.sym()); it != ctrl_.end()) {
        return &it->second;
    }
    return nullptr;
}

} // namespace microsoft_cangjie
