#include "addon/engine.h"
#include "addon/candidate_word.h"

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

int candidateDigitIndex(const fcitx::Key &key) {
    const int sym = static_cast<int>(key.sym());
    if (sym >= FcitxKey_1 && sym <= FcitxKey_9) {
        return sym - FcitxKey_1;
    }
    if (sym >= FcitxKey_KP_1 && sym <= FcitxKey_KP_9) {
        return sym - FcitxKey_KP_1;
    }
    return -1;
}

std::vector<std::string> candidateLabels() {
    std::vector<std::string> labels;
    for (int i = 1; i <= kCandidatesPerPage; ++i) {
        labels.push_back(std::to_string(i) + " ");
    }
    return labels;
}

std::string wordAt(const fcitx::CommonCandidateList &list, int index) {
    return static_cast<const CangjieCandidateWord &>(list.candidate(index))
        .word();
}

} // namespace

MicrosoftCangjieEngine::MicrosoftCangjieEngine(fcitx::Instance *) {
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
    showCodes_ = false;
    showingCandidates_ = false;
    updateUI(ic);
}

void MicrosoftCangjieEngine::keyEvent(const fcitx::InputMethodEntry &,
                                      fcitx::KeyEvent &event) {
    if (event.isRelease()) {
        return;
    }
    const auto &key = event.key();
    if (key.isModifier()) {
        return;
    }
    auto *ic = event.inputContext();

    if (!showingCandidates_ && commitPunctuation(ic, event)) {
        return;
    }
    if (hasCommandModifier(key)) {
        return;
    }

    if (showingCandidates_) {
        handleCandidateKey(ic, event);
        return;
    }
    if (!buffer_.empty() && handleComposingKey(ic, event)) {
        return;
    }
    handleRadicalKey(ic, event);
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
    } else if (key.isLAZ() || key.check(FcitxKey_asterisk)) {
        return false;
    } else {
        if (!hasCommandModifier(key)) {
            resetContext(ic);
        }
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

bool MicrosoftCangjieEngine::commitPunctuation(fcitx::InputContext *ic,
                                               fcitx::KeyEvent &event) {
    const std::string *punct = punctuation_.find(event.key());
    if (!punct) {
        return false;
    }
    if (!buffer_.empty()) {
        // discard the composing buffer before committing punctuation
        resetContext(ic);
    }
    ic->commitString(*punct);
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
        if (list->hasNext()) {
            list->next();
            list->setCursorIndex(0);
            showPreedit(ic, wordAt(*list, list->cursorIndex()));
            ic->updatePreedit();
            ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
        } else {
            list->candidate(list->cursorIndex()).select(ic);
        }

        event.filterAndAccept();
        return;
    }
    // number key
    if (const int index = candidateDigitIndex(key); index >= 0) {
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
    const bool exact = table_.hasExact(buffer_);
    const bool wildcard =
        buffer_.find(CangjieTable::kWildcard) != std::string::npos;
    if (!exact) {
        sound_.playErrorCode();
    }
    showCodes_ = !exact || wildcard;

    auto matches = table_.lookupTolerant(buffer_);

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
    showPreedit(ic, wordAt(list, list.cursorIndex()));
    ic->updatePreedit();
    ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
}

void MicrosoftCangjieEngine::showPreedit(fcitx::InputContext *ic,
                                         const std::string &text) {
    fcitx::Text preedit;
    preedit.append(
        text, fcitx::TextFormatFlags{fcitx::TextFormatFlag::Underline,
                                     fcitx::TextFormatFlag::DontCommit});
    preedit.setCursor(static_cast<int>(text.size()));
    auto &panel = ic->inputPanel();
    panel.setClientPreedit(preedit);
    if (!ic->capabilityFlags().test(fcitx::CapabilityFlag::Preedit)) {
        // Fall back to the input panel only when the client cannot display
        // preedit itself.
        panel.setPreedit(preedit);
    }
}

std::unique_ptr<fcitx::CommonCandidateList>
MicrosoftCangjieEngine::buildCandidateList() {
    auto list = std::make_unique<fcitx::CommonCandidateList>();
    list->setPageSize(kCandidatesPerPage);
    list->setLayoutHint(fcitx::CandidateLayoutHint::Vertical);
    list->setLabels(candidateLabels());
    for (const auto &word : candidates_) {
        std::string comment;
        if (showCodes_) {
            comment = table_.composeDisplay(table_.codeFor(word, buffer_));
        }
        list->append<CangjieCandidateWord>(this, word, std::move(comment));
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
