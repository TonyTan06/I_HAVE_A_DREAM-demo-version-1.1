#include "entities/player.h"

#include <gtest/gtest.h>

TEST(PlayerTest, StartsWithCurrentBaseHealthAndPosition) {
    Player player("Player");
    EXPECT_FLOAT_EQ(player.getX(), 140.0F);
    EXPECT_EQ(player.getHealth(), 1);
    EXPECT_EQ(player.getFaction(), Faction::Friendly);
}

TEST(PlayerTest, ReviveRestoresOneHealthAndClearsPendingAction) {
    Player player("Player");
    ASSERT_TRUE(player.rangedAttack());
    ASSERT_TRUE(player.tryBeginMeleeAttack());
    ASSERT_TRUE(player.startDodge(true));
    // 闪避期间无敌，等闪避结束后再受伤。
    player.update(Player::DODGE_DURATION, 980.0F);
    player.takeDamage();
    ASSERT_FALSE(player.isAlive());
    EXPECT_FALSE(player.revive()); // 死亡演出中不能复活

    player.update(Player::DYING_DURATION, 980.0F);
    ASSERT_TRUE(player.isDead());
    EXPECT_TRUE(player.revive());
    EXPECT_TRUE(player.isAlive());
    EXPECT_EQ(player.getLifeState(), LifeState::Alive);
    EXPECT_EQ(player.getHealth(), 1);
    EXPECT_FALSE(player.consumeRangedAttackRequest());
    EXPECT_FALSE(player.isDodging());
    EXPECT_FALSE(player.isDodgeCoolingDown());
    EXPECT_TRUE(player.isMeleeAttackReady());
    EXPECT_TRUE(player.isRangedAttackReady());
}

TEST(PlayerTest, DefensePreventsBothAttackTypes) {
    Player player("Player");
    player.setDefending(true);
    EXPECT_FALSE(player.tryBeginMeleeAttack());
    EXPECT_FALSE(player.rangedAttack());
    EXPECT_FALSE(player.consumeRangedAttackRequest());
}

TEST(PlayerTest, RangedRequestCanBeConsumedOnce) {
    Player player("Player");
    ASSERT_TRUE(player.rangedAttack());
    EXPECT_TRUE(player.consumeRangedAttackRequest());
    EXPECT_FALSE(player.consumeRangedAttackRequest());
    EXPECT_FALSE(player.rangedAttack());
    player.update(1.0F, 980.0F);
    EXPECT_TRUE(player.rangedAttack());
}

TEST(PlayerTest, PlayerDyingAnimationLastsOneSecond) {
    Player player("Player");
    EXPECT_FLOAT_EQ(player.getDyingDuration(), 1.0F);
    player.takeDamage();

    player.update(0.9F, 980.0F);
    EXPECT_EQ(player.getLifeState(), LifeState::Dying);
    player.update(0.1F, 980.0F);
    EXPECT_EQ(player.getLifeState(), LifeState::Dead);
}

TEST(PlayerTest, DefendingAndDodgingAreMutuallyExclusive) {
    Player player("Player");
    player.setDefending(true);
    ASSERT_EQ(player.getActionState(), ActionState::Blocking);

    // 防御中按下闪避：立刻退出防御开始闪避。
    ASSERT_TRUE(player.startDodge(true));
    EXPECT_EQ(player.getActionState(), ActionState::Dodging);
    EXPECT_FALSE(player.isDefending());

    // 闪避中按住防御：不会进入防御。
    player.setDefending(true);
    EXPECT_TRUE(player.isDodging());
    EXPECT_FALSE(player.isDefending());
}

TEST(PlayerTest, HeldDefenseStartsRightAfterDodgeEnds) {
    Player player("Player");
    ASSERT_TRUE(player.startDodge(true));
    player.update(Player::DODGE_DURATION, 980.0F);
    EXPECT_EQ(player.getActionState(), ActionState::None);

    player.setDefending(true);
    EXPECT_TRUE(player.isDefending());
}

TEST(PlayerTest, HeldDefenseResumesWhenCooldownEnds) {
    Player player("Player");
    player.setDefending(true);
    ASSERT_TRUE(player.blockNextAttack());
    EXPECT_EQ(player.getActionState(), ActionState::None);

    // 冷却中一直按住防御：不会进入防御。
    player.update(1.5F, 980.0F);
    player.setDefending(true);
    EXPECT_FALSE(player.isDefending());

    // 冷却结束，不用重新按下就自动进入防御。
    player.update(0.5F, 980.0F);
    player.setDefending(true);
    EXPECT_TRUE(player.isDefending());
}

TEST(PlayerTest, ReleasingDefenseReturnsToNone) {
    Player player("Player");
    player.setDefending(true);
    player.setDefending(false);
    EXPECT_EQ(player.getActionState(), ActionState::None);
}

TEST(PlayerTest, CannotDefendDuringAnAttack) {
    Player player("Player");
    ASSERT_TRUE(player.tryBeginMeleeAttack());
    player.setDefending(true);
    EXPECT_EQ(player.getActionState(), ActionState::Attacking);

    player.update(Character::ATTACK_DURATION, 980.0F);
    player.setDefending(true);
    EXPECT_TRUE(player.isDefending());
}

TEST(PlayerTest, DodgeCancelsAnAttack) {
    Player player("Player");
    ASSERT_TRUE(player.tryBeginMeleeAttack());
    EXPECT_TRUE(player.startDodge(false));
    EXPECT_TRUE(player.isDodging());
}

TEST(PlayerTest, CannotAttackWhileDodging) {
    Player player("Player");
    ASSERT_TRUE(player.startDodge(true));
    EXPECT_FALSE(player.tryBeginMeleeAttack());
    EXPECT_FALSE(player.rangedAttack());
}

TEST(PlayerTest, RangedAttackReaches720Pixels) {
    Player player("Player");
    EXPECT_FLOAT_EQ(player.getRangedAttackRange(), 720.0F);
}
