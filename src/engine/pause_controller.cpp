#include "engine/pause_controller.h"

void PauseController::request(PauseReason reason) {
    activeReasons_ = static_cast<std::uint8_t>(activeReasons_ | toMask(reason));
}

void PauseController::release(PauseReason reason) {
    activeReasons_ =
        static_cast<std::uint8_t>(activeReasons_ & ~toMask(reason));
}

void PauseController::releaseAll() {
    activeReasons_ = 0;
}

bool PauseController::isPaused() const {
    return activeReasons_ != 0;
}

bool PauseController::isPausedBy(PauseReason reason) const {
    return (activeReasons_ & toMask(reason)) != 0;
}

std::uint8_t PauseController::toMask(PauseReason reason) {
    return static_cast<std::uint8_t>(1U << static_cast<unsigned>(reason));
}
