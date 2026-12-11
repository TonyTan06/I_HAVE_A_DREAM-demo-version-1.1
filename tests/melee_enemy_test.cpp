#include "entities/enemies/melee_enemy.h"

#include "entities/player.h"
#include "systems/combat_system.h"

#include <gtest/gtest.h>

TEST(MeleeEnemyTest, IsAMeleeOnlyEnemyFacingRight) {
    MeleeEnemy enemy;
    EXPECT_EQ(enemy.getFaction(), Faction::Enemy);
    EXPECT_EQ(enemy.getHealth(), 3);
    EXPECT_TRUE(enemy.isFacingRight());
    EXPECT_FLOAT_EQ(enemy.getMeleeAttackInterval(), 0.1F);
    EXPECT_GT(enemy.getMeleeAttackRange(), 0.0F);
    EXPECT_FLOAT_EQ(enemy.getRangedAttackRange(), 0.0F);
}

TEST(MeleeEnemyTest, SwingsEveryIntervalEvenWhenPlayerIsFarAway) {
    MeleeEnemy enemy;
    enemy.setPosition(20.0F, 0.0F);
    Player player("Player");
    player.setPosition(1000.0F, 0.0F);
    const CombatSystem combat;

    EXPECT_TRUE(combat.enemyMeleeAttack(enemy, player, 360.0F).attackPerformed);
    EXPECT_FALSE(combat.enemyMeleeAttack(enemy, player, 360.0F).attackPerformed);
    enemy.update(MeleeEnemy::ATTACK_INTERVAL, 980.0F);
    EXPECT_TRUE(combat.enemyMeleeAttack(enemy, player, 360.0F).attackPerformed);
    EXPECT_TRUE(player.isAlive());
}

TEST(MeleeEnemyTest, StopsAttackingDuringHurtStagger) {
    MeleeEnemy enemy; // 3 滴血
    Player player("Player");
    player.setPosition(1000.0F, 0.0F);
    const CombatSystem combat;

    enemy.takeDamage();
    ASSERT_EQ(enemy.getActionState(), ActionState::Hurt);
    // 硬直 0.3 秒内，就算攻击冷却已经好了也不会出手。
    enemy.update(0.2F, 980.0F);
    EXPECT_FALSE(combat.enemyMeleeAttack(enemy, player, 360.0F).attackPerformed);

    enemy.update(0.1F, 980.0F);
    EXPECT_EQ(enemy.getActionState(), ActionState::None);
    EXPECT_TRUE(combat.enemyMeleeAttack(enemy, player, 360.0F).attackPerformed);
}
