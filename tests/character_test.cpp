#include "entities/character.h"
#include "entities/player.h"

#include <gtest/gtest.h>

TEST(CharacterTest, GravityAndLandingUseWorldGravity) {
    Character character("Character");
    character.setPosition(0.0F, 100.0F);
    character.beginFalling();

    character.update(0.1F, 980.0F);
    EXPECT_NEAR(character.getY(), 90.2F, 0.001F);
    EXPECT_FALSE(character.isGrounded());

    character.landAtHeight(60.0F);
    EXPECT_FLOAT_EQ(character.getY(), 60.0F);
    EXPECT_TRUE(character.isGrounded());
}

TEST(CharacterTest, AttackCooldownsAreIndependent) {
    Character character("Character");
    EXPECT_TRUE(character.tryBeginMeleeAttack());
    EXPECT_FALSE(character.tryBeginMeleeAttack());
    EXPECT_TRUE(character.tryBeginRangedAttack());

    character.update(1.0F, 980.0F);
    EXPECT_TRUE(character.isMeleeAttackReady());
    EXPECT_TRUE(character.isRangedAttackReady());
}

TEST(CharacterTest, DamageKillsAndDeadCharacterCannotAttack) {
    Character character("Character");
    character.takeDamage();
    EXPECT_FALSE(character.isAlive());
    EXPECT_EQ(character.getLifeState(), LifeState::Dying);
    EXPECT_FALSE(character.tryBeginMeleeAttack());
}

TEST(CharacterTest, DyingCharacterIgnoresFurtherDamage) {
    Character character("Character");
    character.takeDamage();
    character.takeDamage();
    character.takeTrueDamage();
    EXPECT_EQ(character.getHealth(), 0);
    EXPECT_EQ(character.getLifeState(), LifeState::Dying);
}

TEST(CharacterTest, TrueDamageAlsoStartsDying) {
    Character character("Character");
    character.takeTrueDamage();
    EXPECT_EQ(character.getLifeState(), LifeState::Dying);
}

TEST(CharacterTest, DyingCharacterStillFallsToTheGround) {
    Character character("Character");
    character.setPosition(0.0F, 100.0F);
    character.beginFalling();
    character.takeDamage();

    character.update(0.1F, 980.0F);
    EXPECT_LT(character.getY(), 100.0F);
}

TEST(CharacterTest, DeadCharacterNoLongerUpdates) {
    Character character("Character");
    character.setPosition(0.0F, 100.0F);
    character.beginFalling();
    character.takeDamage();
    character.update(Character::DEFAULT_DYING_DURATION, 0.0F);
    ASSERT_TRUE(character.isDead());

    character.update(1.0F, 980.0F);
    EXPECT_FLOAT_EQ(character.getY(), 100.0F);
}

TEST(CharacterTest, NegativeGravityScaleIsIgnored) {
    Character character("Character");
    character.setGravityScale(0.5F);
    character.setGravityScale(-1.0F);
    EXPECT_FLOAT_EQ(character.getGravityScale(), 0.5F);
}

TEST(CharacterTest, StartsGrounded) {
    Character character("Character");
    EXPECT_EQ(character.getMovementState(), MovementState::Grounded);
    EXPECT_TRUE(character.isGrounded());
}

TEST(CharacterTest, JumpRisesThenFallsThenLands) {
    Player player("Player");
    player.jump();
    EXPECT_EQ(player.getMovementState(), MovementState::Rising);
    EXPECT_FALSE(player.isGrounded());

    // 360 像素/秒的初速度在 980 的重力下约 0.37 秒到达最高点。
    player.update(0.1F, 980.0F);
    EXPECT_EQ(player.getMovementState(), MovementState::Rising);

    player.update(0.4F, 980.0F);
    EXPECT_EQ(player.getMovementState(), MovementState::Falling);

    player.land();
    EXPECT_EQ(player.getMovementState(), MovementState::Grounded);
}

TEST(CharacterTest, WalkingOffPlatformStartsFalling) {
    Character character("Character");
    character.setPosition(0.0F, 100.0F);
    character.beginFalling();
    EXPECT_EQ(character.getMovementState(), MovementState::Falling);

    character.landAtHeight(40.0F);
    EXPECT_EQ(character.getMovementState(), MovementState::Grounded);
}

TEST(CharacterTest, AttackLastsAttackDurationThenReturnsToNone) {
    Character character("Character");
    ASSERT_TRUE(character.tryBeginMeleeAttack());
    EXPECT_EQ(character.getActionState(), ActionState::Attacking);
    EXPECT_TRUE(character.isPerformingMeleeAttack());

    character.update(0.1F, 980.0F);
    EXPECT_EQ(character.getActionState(), ActionState::Attacking);
    character.update(0.05F, 980.0F);
    EXPECT_EQ(character.getActionState(), ActionState::None);
    EXPECT_FALSE(character.isPerformingMeleeAttack());
}

TEST(CharacterTest, RangedAttackIsNotAMeleeAttack) {
    Character character("Character");
    ASSERT_TRUE(character.tryBeginRangedAttack());
    EXPECT_EQ(character.getActionState(), ActionState::Attacking);
    EXPECT_FALSE(character.isPerformingMeleeAttack());
}

TEST(CharacterTest, DyingClearsTheCurrentAction) {
    Character character("Character");
    ASSERT_TRUE(character.tryBeginMeleeAttack());
    character.takeDamage();
    EXPECT_EQ(character.getActionState(), ActionState::None);
}

TEST(CharacterTest, FatalHitGoesStraightToDyingWithoutHurt) {
    Character character("Character"); // 1 滴血
    character.takeTrueDamage();
    EXPECT_EQ(character.getActionState(), ActionState::None);
    EXPECT_EQ(character.getLifeState(), LifeState::Dying);
}

TEST(CharacterTest, DodgingCharacterTakesNoDamage) {
    Player player("Player");
    ASSERT_TRUE(player.startDodge(true));
    EXPECT_TRUE(player.isInvulnerable());
    player.takeDamage();
    player.takeTrueDamage();
    EXPECT_TRUE(player.isAlive());
    EXPECT_EQ(player.getHealth(), 1);
}

TEST(CharacterTest, TracksTimeSinceLastAttack) {
    Character character("Character");
    EXPECT_FLOAT_EQ(character.getTimeSinceLastAttack(), 0.0F);
    character.update(0.5F, 980.0F);
    EXPECT_FLOAT_EQ(character.getTimeSinceLastAttack(), 0.5F);

    ASSERT_TRUE(character.tryBeginMeleeAttack());
    EXPECT_FLOAT_EQ(character.getTimeSinceLastAttack(), 0.0F);
    character.update(0.3F, 980.0F);
    EXPECT_FLOAT_EQ(character.getTimeSinceLastAttack(), 0.3F);
}
