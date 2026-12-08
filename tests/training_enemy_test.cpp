#include "entities/enemies/melee_enemy.h"

#include <gtest/gtest.h>

TEST(TrainingEnemyTest, HealsToFullAfterFiveSecondsWithoutDamage) {
    MeleeEnemy enemy; // 3 滴血
    enemy.takeDamage();
    ASSERT_EQ(enemy.getHealth(), 2);

    enemy.update(4.9F, 980.0F);
    EXPECT_EQ(enemy.getHealth(), 2);
    enemy.update(0.1F, 980.0F);
    EXPECT_EQ(enemy.getHealth(), 3);
}

TEST(TrainingEnemyTest, NewDamageRestartsTheHealTimer) {
    MeleeEnemy enemy;
    enemy.takeDamage();
    enemy.update(3.0F, 980.0F);
    enemy.takeDamage(); // 硬直已结束，这一下会掉血并重新计时
    ASSERT_EQ(enemy.getHealth(), 1);
    EXPECT_FLOAT_EQ(enemy.getTimeSinceLastDamage(), 0.0F);

    enemy.update(3.0F, 980.0F);
    EXPECT_EQ(enemy.getHealth(), 1);
    enemy.update(2.0F, 980.0F);
    EXPECT_EQ(enemy.getHealth(), 3);
}

TEST(TrainingEnemyTest, HitDuringInvulnerabilityDoesNotRestartTimer) {
    MeleeEnemy enemy;
    enemy.takeDamage();
    enemy.update(0.1F, 980.0F);
    enemy.takeDamage(); // 受击硬直中无敌，不掉血
    EXPECT_EQ(enemy.getHealth(), 2);
    EXPECT_FLOAT_EQ(enemy.getTimeSinceLastDamage(), 0.1F);
}

TEST(TrainingEnemyTest, DyingEnemyDoesNotHeal) {
    MeleeEnemy enemy;
    enemy.takeTrueDamage();
    enemy.update(0.3F, 980.0F);
    enemy.takeTrueDamage();
    enemy.update(0.3F, 980.0F);
    enemy.takeTrueDamage();
    ASSERT_EQ(enemy.getLifeState(), LifeState::Dying);

    enemy.update(6.0F, 980.0F);
    EXPECT_EQ(enemy.getHealth(), 0);
}
