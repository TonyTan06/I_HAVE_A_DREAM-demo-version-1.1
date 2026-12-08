#include "entities/enemies/ranged_enemy.h"

#include "entities/player.h"
#include "systems/combat_system.h"

#include <gtest/gtest.h>

TEST(RangedEnemyTest, IsARangedOnlyEnemyFacingLeft) {
    RangedEnemy enemy;
    EXPECT_EQ(enemy.getFaction(), Faction::Enemy);
    EXPECT_EQ(enemy.getHealth(), 3);
    EXPECT_FALSE(enemy.isFacingRight());
    EXPECT_FLOAT_EQ(enemy.getRangedAttackInterval(), 2.0F);
    EXPECT_FLOAT_EQ(enemy.getRangedAttackRange(), 250.0F);
    EXPECT_FLOAT_EQ(enemy.getMeleeAttackRange(), 0.0F);
}

TEST(RangedEnemyTest, FiresEveryTwoSecondsAcrossTheWholeScene) {
    RangedEnemy enemy;
    enemy.setPosition(1132.0F, 0.0F);
    Player player("Player"); // 默认在 x = 140
    const CombatSystem combat;

    EXPECT_TRUE(combat.tryEnemyRangedAttack(enemy, player).projectileRequested);
    EXPECT_FALSE(combat.tryEnemyRangedAttack(enemy, player).projectileRequested);
    enemy.update(1.0F, 980.0F);
    EXPECT_FALSE(combat.tryEnemyRangedAttack(enemy, player).projectileRequested);
    enemy.update(1.0F, 980.0F);
    EXPECT_TRUE(combat.tryEnemyRangedAttack(enemy, player).projectileRequested);
}
