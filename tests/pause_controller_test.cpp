#include "engine/pause_controller.h"

#include <gtest/gtest.h>

TEST(PauseControllerTest, StartsUnpaused) {
    const PauseController pause;

    EXPECT_FALSE(pause.isPaused());
    EXPECT_FALSE(pause.isPausedBy(PauseReason::PauseMenu));
}

TEST(PauseControllerTest, StaysPausedUntilEveryReasonIsReleased) {
    PauseController pause;
    pause.request(PauseReason::PauseMenu);
    pause.request(PauseReason::SystemDialog);

    pause.release(PauseReason::PauseMenu);
    EXPECT_TRUE(pause.isPaused());
    EXPECT_FALSE(pause.isPausedBy(PauseReason::PauseMenu));
    EXPECT_TRUE(pause.isPausedBy(PauseReason::SystemDialog));

    pause.release(PauseReason::SystemDialog);
    EXPECT_FALSE(pause.isPaused());
}

TEST(PauseControllerTest, RepeatedRequestFromOneReasonCountsOnce) {
    PauseController pause;
    pause.request(PauseReason::PauseMenu);
    pause.request(PauseReason::PauseMenu);

    pause.release(PauseReason::PauseMenu);
    EXPECT_FALSE(pause.isPaused());
}

TEST(PauseControllerTest, ReleaseAllClearsEveryReason) {
    PauseController pause;
    pause.request(PauseReason::PauseMenu);
    pause.request(PauseReason::WindowFocusLost);

    pause.releaseAll();
    EXPECT_FALSE(pause.isPaused());
}
