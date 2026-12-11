#include "entities/action_state.h"

#include <gtest/gtest.h>

#include <array>

TEST(ActionStateTest, AllowsOnlyTheDocumentedTransitions) {
    constexpr std::array<ActionState, 5> all{
        ActionState::None, ActionState::Attacking, ActionState::Blocking,
        ActionState::Dodging, ActionState::Hurt};
    struct Rule {
        ActionState from;
        ActionState to;
    };
    // 任何动作回到 None 都允许，在下面单独判断。
    constexpr std::array<Rule, 8> allowed{{
        {ActionState::None, ActionState::Attacking},
        {ActionState::None, ActionState::Blocking},
        {ActionState::None, ActionState::Dodging},
        {ActionState::None, ActionState::Hurt},
        {ActionState::Attacking, ActionState::Dodging},
        {ActionState::Attacking, ActionState::Hurt},
        {ActionState::Blocking, ActionState::Dodging},
        {ActionState::Blocking, ActionState::Hurt},
    }};

    for (const ActionState from : all) {
        for (const ActionState to : all) {
            bool expected = to == ActionState::None;
            for (const Rule& rule : allowed) {
                if (rule.from == from && rule.to == to) expected = true;
            }
            EXPECT_EQ(isAllowedActionTransition(from, to), expected)
                << "from " << static_cast<int>(from)
                << " to " << static_cast<int>(to);
        }
    }
}

TEST(ActionStateTest, DodgingCannotBeHurt) {
    ActionStateMachine stateMachine;
    ASSERT_TRUE(stateMachine.transitionTo(ActionState::Dodging));
    EXPECT_FALSE(stateMachine.transitionTo(ActionState::Hurt));
    EXPECT_FALSE(stateMachine.transitionTo(ActionState::Blocking));
    EXPECT_TRUE(stateMachine.transitionTo(ActionState::None));
}

TEST(ActionStateTest, BlockingCannotStartAnAttack) {
    ActionStateMachine stateMachine;
    ASSERT_TRUE(stateMachine.transitionTo(ActionState::Blocking));
    EXPECT_FALSE(stateMachine.transitionTo(ActionState::Attacking));
    EXPECT_TRUE(stateMachine.transitionTo(ActionState::Dodging));
}
