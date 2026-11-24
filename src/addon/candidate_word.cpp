#include "addon/candidate_word.h"
#include "addon/engine.h"

#include <fcitx/inputcontext.h>
#include <fcitx/text.h>

namespace microsoft_cangjie {

CangjieCandidateWord::CangjieCandidateWord(MicrosoftCangjieEngine *engine,
                                           std::string word)
    : engine_(engine), word_(std::move(word)) {
    setText(fcitx::Text(word_));
}

void CangjieCandidateWord::select(fcitx::InputContext *ic) const {
    auto *engine = engine_;
    ic->commitString(word_);
    engine->resetContext(ic);
}

} // namespace microsoft_cangjie
