#pragma once

#include <canberra.h>

namespace microsoft_cangjie {

class ErrorSound {
  public:
    ErrorSound();
    ~ErrorSound();

    ErrorSound(const ErrorSound &) = delete;
    ErrorSound &operator=(const ErrorSound &) = delete;

    void playErrorCode();

  private:
    void play(const char *eventId, const char *description);

    ca_context *context_ = nullptr;
};

} // namespace microsoft_cangjie
