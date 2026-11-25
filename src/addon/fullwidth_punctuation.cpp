#include "addon/fullwidth_punctuation.h"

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
    ctrlShift_[FcitxKey_1] = "！";
    ctrlShift_[FcitxKey_exclam] = "！";
    ctrlShift_[FcitxKey_9] = "「";
    ctrlShift_[FcitxKey_parenleft] = "「";
    ctrlShift_[FcitxKey_0] = "」"; // btw microsoft cangjie has no this key, I don't know why, but i added it here lol
    ctrlShift_[FcitxKey_parenright] = "」";
    ctrlShift_[FcitxKey_comma] = "《";
    ctrlShift_[FcitxKey_less] = "《";
    ctrlShift_[FcitxKey_period] = "》";
    ctrlShift_[FcitxKey_greater] = "》";
    ctrlShift_[FcitxKey_slash] = "？";
    ctrlShift_[FcitxKey_question] = "？";
    ctrlShift_[FcitxKey_bracketleft] = "｛";
    ctrlShift_[FcitxKey_braceleft] = "｛";
    ctrlShift_[FcitxKey_bracketright] = "｝";
    ctrlShift_[FcitxKey_braceright] = "｝";
    ctrlShift_[FcitxKey_semicolon] = "：";
    ctrlShift_[FcitxKey_colon] = "：";
    ctrlShift_[FcitxKey_apostrophe] = "＂";
    ctrlShift_[FcitxKey_quotedbl] = "＂";
}

const std::string *FullwidthPunctuation::find(const fcitx::Key &key) const {
    const auto &states = key.states();
    const bool hasCtrl = states.test(fcitx::KeyState::Ctrl);
    const bool hasShift = states.test(fcitx::KeyState::Shift);
    const bool hasAlt = states.test(fcitx::KeyState::Alt);
    const bool hasSuper = states.test(fcitx::KeyState::Super);

    if (!hasCtrl || hasAlt || hasSuper) {
        return nullptr;
    }

    const auto &table = hasShift ? ctrlShift_ : ctrl_;
    if (auto it = table.find(key.sym()); it != table.end()) {
        return &it->second;
    }

    return nullptr;
}

} // namespace microsoft_cangjie
