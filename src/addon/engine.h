#pragma once

#include "addon/fullwidth_punctuation.h"
#include "core/cangjie_table.h"
#include "core/sound.h"

#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/candidatelist.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>
#include <memory>
#include <string>
#include <vector>

namespace microsoft_cangjie {

class MicrosoftCangjieEngine : public fcitx::InputMethodEngineV2 {
  public:
    explicit MicrosoftCangjieEngine(fcitx::Instance *instance);

    void activate(const fcitx::InputMethodEntry &entry,
                  fcitx::InputContextEvent &event) override;
    void deactivate(const fcitx::InputMethodEntry &entry,
                    fcitx::InputContextEvent &event) override;
    void reset(const fcitx::InputMethodEntry &entry,
               fcitx::InputContextEvent &event) override;
    void keyEvent(const fcitx::InputMethodEntry &entry,
                  fcitx::KeyEvent &event) override;

    void resetContext(fcitx::InputContext *ic);

  private:
    bool handleComposingKey(fcitx::InputContext *ic, fcitx::KeyEvent &event);
    bool handleRadicalKey(fcitx::InputContext *ic, fcitx::KeyEvent &event);
    bool commitPunctuation(fcitx::InputContext *ic, fcitx::KeyEvent &event);
    void handleCandidateKey(fcitx::InputContext *ic, fcitx::KeyEvent &event);

    void lookupAndShowCandidates(fcitx::InputContext *ic);
    void moveHighlight(fcitx::InputContext *ic,
                       fcitx::CommonCandidateList &list, int delta);

    void updateUI(fcitx::InputContext *ic);
    void showPreedit(fcitx::InputContext *ic, const std::string &text);
    std::unique_ptr<fcitx::CommonCandidateList> buildCandidateList();

    fcitx::Instance *instance_;
    CangjieTable table_;
    FullwidthPunctuation punctuation_;
    ErrorSound sound_;
    std::string buffer_; // input buffer
    std::vector<std::string> candidates_;
    bool showingCandidates_ = false;
    bool showCodes_ = false;
};

class MicrosoftCangjieEngineFactory : public fcitx::AddonFactory {
  public:
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
        return new MicrosoftCangjieEngine(manager->instance());
    }
};

} // namespace microsoft_cangjie
