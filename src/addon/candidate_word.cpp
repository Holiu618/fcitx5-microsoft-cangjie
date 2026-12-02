#include "addon/candidate_word.h"
#include "addon/engine.h"

#include <fcitx/inputcontext.h>
#include <fcitx/text.h>

namespace microsoft_cangjie {

CangjieCandidateWord::CangjieCandidateWord(MicrosoftCangjieEngine *engine,
                                           std::string word,
                                           std::string comment)
    : engine_(engine), word_(std::move(word)) {
    setText(fcitx::Text(word_));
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
