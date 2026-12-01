#include "core/sound.h"

namespace microsoft_cangjie {

namespace {

constexpr uint32_t kSoundId = 1;
} // namespace

ErrorSound::ErrorSound() {
    if (int err = ca_context_create(&context_); err != CA_SUCCESS) {
        context_ = nullptr;
        return;
    }
    ca_context_change_props(context_, CA_PROP_APPLICATION_NAME, "微軟倉頡",
                            CA_PROP_APPLICATION_ID,
                            "org.fcitx.Fcitx5.MicrosoftCangjie", nullptr);
}

ErrorSound::~ErrorSound() {
    if (context_) {
        ca_context_destroy(context_);
    }
}

void ErrorSound::playErrorCode() {
    play("dialog-warning", "Invalid Cangjie code");
}

void ErrorSound::play(const char *eventId, const char *description) {
    if (!context_) {
        return;
    }
    ca_context_cancel(context_, kSoundId);
    const int err =
        ca_context_play(context_, kSoundId, CA_PROP_EVENT_ID, eventId,
                        CA_PROP_EVENT_DESCRIPTION, description,
                        CA_PROP_CANBERRA_CACHE_CONTROL, "permanent", nullptr);
}
} // namespace microsoft_cangjie
