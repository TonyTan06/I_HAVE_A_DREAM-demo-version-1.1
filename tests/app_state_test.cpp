#include "engine/app_state.h"

#include <gtest/gtest.h>

#include <array>

namespace {

constexpr std::array<AppState, 5> ALL_APP_STATES{
    AppState::Booting, AppState::MainMenu, AppState::Loading,
    AppState::InGame, AppState::Exiting};

} // namespace

TEST(AppStateTest, AllowsOnlyTheDocumentedTransitions) {
    struct Rule {
        AppState from;
        AppState to;
    };
    constexpr std::array<Rule, 11> allowed{{
        {AppState::Booting, AppState::MainMenu},
        {AppState::Booting, AppState::Loading},
        {AppState::Booting, AppState::Exiting},
        {AppState::MainMenu, AppState::Loading},
        {AppState::MainMenu, AppState::Exiting},
        {AppState::Loading, AppState::InGame},
        {AppState::Loading, AppState::MainMenu},
        {AppState::Loading, AppState::Exiting},
        {AppState::InGame, AppState::Loading},
        {AppState::InGame, AppState::MainMenu},
        {AppState::InGame, AppState::Exiting},
    }};

    for (const AppState from : ALL_APP_STATES) {
        for (const AppState to : ALL_APP_STATES) {
            bool expected = false;
            for (const Rule& rule : allowed) {
                if (rule.from == from && rule.to == to) expected = true;
            }
            EXPECT_EQ(isAllowedAppTransition(from, to), expected)
                << "from " << static_cast<int>(from)
                << " to " << static_cast<int>(to);
        }
    }
}

TEST(AppStateTest, ExitingIsTerminal) {
    AppStateMachine stateMachine(AppState::Exiting);

    for (const AppState next : ALL_APP_STATES) {
        EXPECT_FALSE(stateMachine.transitionTo(next));
    }
    EXPECT_EQ(stateMachine.getCurrentState(), AppState::Exiting);
}

TEST(AppStateTest, FollowsTheNormalStartupPath) {
    AppStateMachine stateMachine;

    EXPECT_EQ(stateMachine.getCurrentState(), AppState::Booting);
    EXPECT_TRUE(stateMachine.transitionTo(AppState::Loading));
    EXPECT_TRUE(stateMachine.transitionTo(AppState::InGame));
    EXPECT_TRUE(stateMachine.transitionTo(AppState::Exiting));
}
