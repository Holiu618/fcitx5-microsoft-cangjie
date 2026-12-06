#include "addon/candidate_word.h"
#include "addon/engine.h"
#include <fcitx-utils/utf8.h>

#include <string>
#include <utility>

#include <fcitx/inputcontext.h>
#include <fcitx/text.h>

namespace microsoft_cangjie {

namespace {

constexpr std::size_t kWordColumnWidth = 6; // not sure, but look alike

std::string padWord(const std::string &word) {
    std::string text = word;
    for (auto n = fcitx::utf8::length(word); n < kWordColumnWidth; ++n) {
        text += "\xE3\x80\x80";
    }
    return text;
}

} // namespace

CangjieCandidateWord::CangjieCandidateWord(MicrosoftCangjieEngine *engine,
                                           std::string word,
                                           std::string comment)
    : engine_(engine), word_(std::move(word)) {
    setText(fcitx::Text(padWord(word_)));
    if (!comment.empty()) {
        setComment(fcitx::Text(std::move(comment)));
    }
}

void CangjieCandidateWord::select(fcitx::InputContext *ic) const {
    auto *engine = engine_;
    ic->commitString(word_);
    engine->resetContext(ic);
}

} // namespace microsoft_cangjie
