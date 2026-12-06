#pragma once

#include <fcitx/candidatelist.h>
#include <string>

namespace microsoft_cangjie {

class MicrosoftCangjieEngine;

class CangjieCandidateWord : public fcitx::CandidateWord {
  public:
    CangjieCandidateWord(MicrosoftCangjieEngine *engine, std::string word,
                         std::string comment = {});

    void select(fcitx::InputContext *ic) const override;
    const std::string &word() const { return word_; }

  private:
    MicrosoftCangjieEngine *engine_;
    std::string word_;
};

} // namespace microsoft_cangjie
