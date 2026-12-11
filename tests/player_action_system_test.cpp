#include "entities/player.h"
#include "systems/player_action_system.h"

#include <gtest/gtest.h>

TEST(PlayerActionSystemTest, MovesFromDeviceIndependentInput) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.moveLeftHeld = true;

    actions.applyActions(player, input, 0.5F);
    EXPECT_FLOAT_EQ(player.getX(), 20.0F);
    EXPECT_FALSE(player.isFacingRight());
}

TEST(PlayerActionSystemTest, OppositeDirectionsKeepIdleFacing) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.moveLeftHeld = true;
    input.moveRightHeld = true;

    actions.applyActions(player, input, 0.5F);
    EXPECT_FLOAT_EQ(player.getX(), 140.0F);
    EXPECT_TRUE(player.isFacingRight());
    EXPECT_FALSE(player.isMovingHorizontally());
}

TEST(PlayerActionSystemTest, DefenseSuppressesAttackRequests) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.defendHeld = true;
    input.meleeAttackHeld = true;
    input.rangedAttackHeld = true;

    const auto result = actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(player.isDefending());
    EXPECT_FALSE(result.playerMeleeAttackRequested);
    EXPECT_FALSE(player.consumeRangedAttackRequest());
}

TEST(PlayerActionSystemTest, ReportsMeleeAndQueuesRangedSeparately) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.meleeAttackHeld = true;
    input.rangedAttackHeld = true;

    const auto result = actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(result.playerMeleeAttackRequested);
    EXPECT_TRUE(player.consumeRangedAttackRequest());
}

TEST(PlayerActionSystemTest, DodgeUsesFacingWhenNoDirectionHeld) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.dodgePressed = true;

    actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(player.isDodging());
    player.update(0.2F, 980.0F);
    EXPECT_FLOAT_EQ(player.getX(), 380.0F);
}

TEST(PlayerActionSystemTest, HoldingRangedAttackFiresEveryCooldown) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.rangedAttackHeld = true;

    actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(player.consumeRangedAttackRequest());

    // 按住不放：冷却没好时不出手。
    player.update(0.5F, 980.0F);
    actions.applyActions(player, input, 0.0F);
    EXPECT_FALSE(player.consumeRangedAttackRequest());

    // 冷却一好就自动出下一次，不用重新按下。
    player.update(0.5F, 980.0F);
    actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(player.consumeRangedAttackRequest());
}

TEST(PlayerActionSystemTest, HoldingMeleeAttackKeepsRequestingAttacks) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.meleeAttackHeld = true;

    EXPECT_TRUE(actions.applyActions(player, input, 0.0F).playerMeleeAttackRequested);
    EXPECT_TRUE(actions.applyActions(player, input, 0.0F).playerMeleeAttackRequested);
}

TEST(PlayerActionSystemTest, DodgePressedWhileDefendingHeldDodges) {
    Player player("Player");
    PlayerActionSystem actions;
    PlayerInputState input;
    input.defendHeld = true;
    actions.applyActions(player, input, 0.0F);
    ASSERT_TRUE(player.isDefending());

    input.dodgePressed = true;
    actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(player.isDodging());
    EXPECT_FALSE(player.isDefending());

    // 闪避结束后，防御键还按着就直接进入防御。
    input.dodgePressed = false;
    player.update(Player::DODGE_DURATION, 980.0F);
    actions.applyActions(player, input, 0.0F);
    EXPECT_TRUE(player.isDefending());
}

namespace {

// 主角目前只有 1 滴血，受击即死；测试里给 2 滴血，才能观察受击硬直。
class TwoHealthPlayer final : public Player {
public:
    TwoHealthPlayer()
        : Player("Player") {
        health_ = 2;
    }
};

} // namespace

TEST(PlayerActionSystemTest, IgnoresAllInputWhileHurt) {
    TwoHealthPlayer player;
    PlayerActionSystem actions;
    PlayerInputState input;
    input.moveRightHeld = true;
    input.jumpPressed = true;
    input.meleeAttackHeld = true;
    input.dodgePressed = true;

    player.takeDamage();
    ASSERT_EQ(player.getActionState(), ActionState::Hurt);
    const auto result = actions.applyActions(player, input, 0.1F);
    EXPECT_FLOAT_EQ(player.getX(), 140.0F);
    EXPECT_TRUE(player.isGrounded());
    EXPECT_FALSE(result.playerMeleeAttackRequested);
    EXPECT_FALSE(player.isDodging());
}
