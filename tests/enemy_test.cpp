#include "test_enemy_fixture.h"

#include <gtest/gtest.h>

TEST(EnemyTest, BaseEnemyCarriesEnemyFactionAndDetectionRange) {
    TestEnemy enemy;
    EXPECT_TRUE(enemy.isAlive());
    EXPECT_EQ(enemy.getFaction(), Faction::Enemy);
    EXPECT_FALSE(enemy.isFacingRight());
    EXPECT_FLOAT_EQ(enemy.getDetectionRange(), 200.0F);
    EXPECT_TRUE(enemy.dropLoot().empty());
}

TEST(EnemyTest, BaseEnemyUsesCharacterAttackCooldowns) {
    TestEnemy enemy;
    EXPECT_TRUE(enemy.tryBeginMeleeAttack());
    EXPECT_FALSE(enemy.tryBeginMeleeAttack());
    enemy.update(1.0F, 980.0F);
    EXPECT_TRUE(enemy.tryBeginMeleeAttack());
}

TEST(EnemyTest, EnemyDyingAnimationLastsHalfASecond) {
    TestEnemy enemy; // 2 点血
    enemy.takeDamage();
    EXPECT_TRUE(enemy.isAlive());
    enemy.update(Character::DEFAULT_HURT_DURATION, 980.0F); // 等受击硬直结束
    enemy.takeDamage();
    EXPECT_EQ(enemy.getLifeState(), LifeState::Dying);
    EXPECT_FALSE(enemy.tryBeginMeleeAttack());

    enemy.update(0.4F, 980.0F);
    EXPECT_EQ(enemy.getLifeState(), LifeState::Dying);
    enemy.update(0.1F, 980.0F);
    EXPECT_EQ(enemy.getLifeState(), LifeState::Dead);
}

TEST(EnemyTest, SurvivingAHitCausesAShortInvulnerableStagger) {
    TestEnemy enemy; // 2 点血
    ASSERT_TRUE(enemy.tryBeginMeleeAttack());
    enemy.takeDamage();
    EXPECT_EQ(enemy.getHealth(), 1);
    EXPECT_EQ(enemy.getActionState(), ActionState::Hurt); // 打断了攻击
    EXPECT_TRUE(enemy.isInvulnerable());

    // 硬直期间不会再受伤，也不能攻击。
    enemy.takeDamage();
    EXPECT_EQ(enemy.getHealth(), 1);
    enemy.update(0.1F, 980.0F);
    EXPECT_EQ(enemy.getActionState(), ActionState::Hurt);

    enemy.update(0.2F, 980.0F);
    EXPECT_EQ(enemy.getActionState(), ActionState::None);
    EXPECT_FALSE(enemy.isInvulnerable());

    // 攻击冷却照常计算：从上次出手算起满 1 秒后才能再攻击。
    enemy.update(0.7F, 980.0F);
    EXPECT_TRUE(enemy.tryBeginMeleeAttack());
}

TEST(EnemyTest, HurtLastsPointThreeSeconds) {
    TestEnemy enemy;
    EXPECT_FLOAT_EQ(enemy.getHurtDuration(), 0.3F);
    enemy.takeDamage();
    enemy.update(0.25F, 980.0F);
    EXPECT_EQ(enemy.getActionState(), ActionState::Hurt);
    enemy.update(0.05F, 980.0F);
    EXPECT_EQ(enemy.getActionState(), ActionState::None);
}

TEST(EnemyTest, MaxHealthIsSetByTheEnemyType) {
    TestEnemy enemy;
    EXPECT_EQ(enemy.getMaxHealth(), 2);
    enemy.takeDamage();
    EXPECT_EQ(enemy.getMaxHealth(), 2);
}
