#include "addon/engine.h"

#include "core/table_locator.h"

#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/log.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputpanel.h>
#include <fcitx/text.h>
#include <string>
#include <string_view>
#include <utility>

namespace microsoft_cangjie {

namespace {

FCITX_DEFINE_LOG_CATEGORY(cangjie_log, "microsoft-cangjie")

class Candidate : public fcitx::CandidateWord {
  public:
    Candidate(MicrosoftCangjieEngine *engine, const std::string &word)
        : engine_(engine), word_(word) {}
    void select(fcitx::InputContext *ic) const override {
        ic->commitString(word_);
    }

  private:
    MicrosoftCangjieEngine *engine_;
    std::string word_;
};

} // namespace

// same as microsoft cangjie
constexpr std::size_t kMaxCodeLength = 5;
constexpr int kCandidatesPerPage = 9;

#ifdef FCITX5_MICROSOFT_CANGJIE_DATA_DIR
constexpr std::string_view kInstalledDataDir =
    FCITX5_MICROSOFT_CANGJIE_DATA_DIR;
#else
constexpr std::string_view kInstalledDataDir;
#endif

bool hasCommandModifier(const fcitx::Key &key) {
    return key.states().test(fcitx::KeyState::Ctrl) ||
           key.states().test(fcitx::KeyState::Alt) ||
           key.states().test(fcitx::KeyState::Super);
}

MicrosoftCangjieEngine::MicrosoftCangjieEngine(fcitx::Instance *instance)
    : instance_(instance) {
    if (auto path = locateTableFile(kInstalledDataDir)) {
        if (!table_.loadFromFile(path->string())) {
            FCITX_LOGC(cangjie_log, Warn) << "Failed to load table: " << *path;
        }
    } else {
        FCITX_LOGC(cangjie_log, Warn) << "Table file not found";
    }
}

void MicrosoftCangjieEngine::activate(const fcitx::InputMethodEntry &,
                                      fcitx::InputContextEvent &event) {
    updateUI(event.inputContext());
}

void MicrosoftCangjieEngine::deactivate(const fcitx::InputMethodEntry &,
                                        fcitx::InputContextEvent &event) {
    resetContext(event.inputContext());
}

void MicrosoftCangjieEngine::reset(const fcitx::InputMethodEntry &,
                                   fcitx::InputContextEvent &event) {
    resetContext(event.inputContext());
}

void MicrosoftCangjieEngine::resetContext(fcitx::InputContext *ic) {
    buffer_.clear();
    candidates_.clear();
    showingCandidates_ = false;
    updateUI(ic);
}

void MicrosoftCangjieEngine::keyEvent(const fcitx::InputMethodEntry &,
                                      fcitx::KeyEvent &event) {
    if (event.isRelease()) {
        return;
    }
    const auto &key = event.key();
    if (key.isModifier() || hasCommandModifier(key)) {
        return;
    }
    auto *ic = event.inputContext();

    if (showingCandidates_) {
        handleCandidateKey(ic, event);
        return;
    }
    handleComposingKey(ic, event);
}

bool MicrosoftCangjieEngine::handleComposingKey(fcitx::InputContext *ic,
                                                fcitx::KeyEvent &event) {
    const auto &key = event.key();
    if (key.check(FcitxKey_Escape)) {
        resetContext(ic);
    } else if (key.check(FcitxKey_BackSpace)) {
        buffer_.pop_back();
        updateUI(ic);
    } else if (key.check(FcitxKey_space)) {
        lookupAndShowCandidates(ic);
    } else {
        return false;
    }
    event.filterAndAccept();
    return true;
}

bool MicrosoftCangjieEngine::handleRadicalKey(fcitx::InputContext *ic,
                                              fcitx::KeyEvent &event) {
    const auto &key = event.key();
    const bool wildcard = key.check(FcitxKey_asterisk);
    if (!key.isLAZ() && !wildcard) {
        return false;
    }
    if (buffer_.size() < kMaxCodeLength) {
        buffer_.push_back(wildcard ? CangjieTable::kWildcard
                                   : static_cast<char>(key.sym()));
        updateUI(ic);
    }
    event.filterAndAccept();
    return true;
}

void MicrosoftCangjieEngine::handleCandidateKey(fcitx::InputContext *ic,
                                                fcitx::KeyEvent &event) {
    const auto &key = event.key();
    auto *list = dynamic_cast<fcitx::CommonCandidateList *>(
        ic->inputPanel().candidateList().get());
    if (!list || list->size() == 0) {
        resetContext(ic);
        return;
    }

    if (key.check(FcitxKey_Escape) || key.check(FcitxKey_BackSpace)) {
        resetContext(ic);
        event.filterAndAccept();
        return;
    }
    if (key.check(FcitxKey_Down)) {
        moveHighlight(ic, *list, +1);
        event.filterAndAccept();
        return;
    }
    if (key.check(FcitxKey_Up)) {
        moveHighlight(ic, *list, -1);
        event.filterAndAccept();
        return;
    }
    if (key.check(FcitxKey_Return) || key.check(FcitxKey_KP_Enter)) {
        list->candidate(list->cursorIndex()).select(ic);
        event.filterAndAccept();
        return;
    }
    if (key.check(FcitxKey_space)) {
        list->next();
        list->setCursorIndex(0);
        showPreedit(ic, list->candidate(list->cursorIndex()).text().toString());
        ic->updatePreedit();
        ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
        event.filterAndAccept();
        return;
    }
    // number key
    if (const int index = static_cast<int>(key.sym()) - FcitxKey_1;
        index >= 0) {
        if (index < list->size()) {
            list->candidate(index).select(ic);
        }
        event.filterAndAccept();
        return;
    }

    list->candidate(list->cursorIndex()).select(ic);
    handleRadicalKey(ic, event);
}

void MicrosoftCangjieEngine::lookupAndShowCandidates(fcitx::InputContext *ic) {
    auto matches = table_.lookup(buffer_);
    if (matches.empty()) {
        resetContext(ic);
        return;
    }
    if (matches.size() == 1) {
        ic->commitString(matches.front());
        resetContext(ic);
        return;
    }
    candidates_ = std::move(matches);
    showingCandidates_ = true;
    updateUI(ic);
}

void MicrosoftCangjieEngine::moveHighlight(fcitx::InputContext *ic,
                                           fcitx::CommonCandidateList &list,
                                           int delta) {
    const int count = list.size();
    if (count <= 0) {
        return;
    }
    list.setCursorIndex((list.cursorIndex() + delta + count) % count);
    showPreedit(ic, list.candidate(list.cursorIndex()).text().toString());
    ic->updatePreedit();
    ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
}

void MicrosoftCangjieEngine::showPreedit(fcitx::InputContext *ic,
                                         const std::string &text) {
    fcitx::Text preedit;
    preedit.append(text, fcitx::TextFormatFlag::Underline);
    preedit.setCursor(static_cast<int>(text.size()));
    ic->inputPanel().setClientPreedit(preedit);
}

std::unique_ptr<fcitx::CommonCandidateList>
MicrosoftCangjieEngine::buildCandidateList() {
    auto list = std::make_unique<fcitx::CommonCandidateList>();
    list->setPageSize(kCandidatesPerPage);
    list->setLayoutHint(fcitx::CandidateLayoutHint::Vertical);
    for (const auto &word : candidates_) {
        list->append<Candidate>(this, word);
    }
    list->setCursorIndex(0);
    return list;
}

void MicrosoftCangjieEngine::updateUI(fcitx::InputContext *ic) {
    if (!ic) {
        return;
    }
    auto &panel = ic->inputPanel();
    panel.reset();

    const bool hasCandidates = showingCandidates_ && !candidates_.empty();
    if (!buffer_.empty()) {
        showPreedit(ic, hasCandidates ? candidates_.front()
                                      : table_.composeDisplay(buffer_));
    }
    if (hasCandidates) {
        panel.setCandidateList(buildCandidateList());
    }
    ic->updatePreedit();
    ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
}

} // namespace microsoft_cangjie

FCITX_ADDON_FACTORY(microsoft_cangjie::MicrosoftCangjieEngineFactory);
