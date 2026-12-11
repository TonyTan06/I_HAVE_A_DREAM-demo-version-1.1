#include "entities/life_state.h"

#include "state_listener_helpers.h"

#include <gtest/gtest.h>

#include <array>

TEST(LifeStateTest, AllowsOnlyTheDocumentedTransitions) {
    constexpr std::array<LifeState, 3> all{
        LifeState::Alive, LifeState::Dying, LifeState::Dead};
    struct Rule {
        LifeState from;
        LifeState to;
    };
    constexpr std::array<Rule, 3> allowed{{
        {LifeState::Alive, LifeState::Dying},
        {LifeState::Dying, LifeState::Dead},
        {LifeState::Dead, LifeState::Alive},
    }};

    for (const LifeState from : all) {
        for (const LifeState to : all) {
            bool expected = false;
            for (const Rule& rule : allowed) {
                if (rule.from == from && rule.to == to) expected = true;
            }
            EXPECT_EQ(isAllowedLifeTransition(from, to), expected)
                << "from " << static_cast<int>(from)
                << " to " << static_cast<int>(to);
        }
    }
}

TEST(LifeStateTest, CannotSkipTheDyingAnimation) {
    LifeStateMachine stateMachine;
    EXPECT_FALSE(stateMachine.transitionTo(LifeState::Dead));
    EXPECT_TRUE(stateMachine.transitionTo(LifeState::Dying));
    EXPECT_FALSE(stateMachine.transitionTo(LifeState::Alive));
    EXPECT_TRUE(stateMachine.transitionTo(LifeState::Dead));
    EXPECT_TRUE(stateMachine.transitionTo(LifeState::Alive));
}

TEST(LifeStateTest, NotifiesListenersOfEachStep) {
    LifeStateMachine stateMachine;
    int notificationCount = 0;
    stateMachine.addStateChangedListener(
        StateChangeCounter{notificationCount});

    stateMachine.transitionTo(LifeState::Dying);
    stateMachine.transitionTo(LifeState::Dead);
    EXPECT_EQ(notificationCount, 2);
}
