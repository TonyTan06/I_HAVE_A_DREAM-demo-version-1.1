#include "scenes/level_state.h"

#include <gtest/gtest.h>

#include <array>

TEST(LevelStateTest, AllowsOnlyTheDocumentedTransitions) {
    constexpr std::array<LevelState, 4> all{
        LevelState::Preparing, LevelState::InProgress,
        LevelState::Victory, LevelState::Defeat};
    struct Rule {
        LevelState from;
        LevelState to;
    };
    constexpr std::array<Rule, 5> allowed{{
        {LevelState::Preparing, LevelState::InProgress},
        {LevelState::InProgress, LevelState::Victory},
        {LevelState::InProgress, LevelState::Defeat},
        {LevelState::Victory, LevelState::Preparing},
        {LevelState::Defeat, LevelState::Preparing},
    }};

    for (const LevelState from : all) {
        for (const LevelState to : all) {
            bool expected = false;
            for (const Rule& rule : allowed) {
                if (rule.from == from && rule.to == to) expected = true;
            }
            EXPECT_EQ(isAllowedLevelTransition(from, to), expected)
                << "from " << static_cast<int>(from)
                << " to " << static_cast<int>(to);
        }
    }
}

TEST(LevelStateTest, ResultCannotFlipFromVictoryToDefeat) {
    LevelStateMachine stateMachine;

    EXPECT_EQ(stateMachine.getCurrentState(), LevelState::Preparing);
    EXPECT_TRUE(stateMachine.transitionTo(LevelState::InProgress));
    EXPECT_TRUE(stateMachine.transitionTo(LevelState::Victory));
    EXPECT_FALSE(stateMachine.transitionTo(LevelState::Defeat));
    EXPECT_EQ(stateMachine.getCurrentState(), LevelState::Victory);
}

TEST(LevelStateTest, RestartingGoesBackThroughPreparing) {
    LevelStateMachine stateMachine(LevelState::Defeat);

    EXPECT_FALSE(stateMachine.transitionTo(LevelState::InProgress));
    EXPECT_TRUE(stateMachine.transitionTo(LevelState::Preparing));
    EXPECT_TRUE(stateMachine.transitionTo(LevelState::InProgress));
}
