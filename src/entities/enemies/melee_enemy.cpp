#include "entities/enemies/melee_enemy.h"

MeleeEnemy::MeleeEnemy()
    : TrainingEnemy("MELEE_ENEMY") {
    health_ = BASE_HEALTH;
    maxHealth_ = BASE_HEALTH;
    setHitboxSize(HITBOX_WIDTH, HITBOX_HEIGHT);
    meleeAttackInterval_ = ATTACK_INTERVAL;
    meleeAttackRange_ = MELEE_RANGE;
    rangedAttackRange_ = 0.0F; // 不会远程攻击
    // 索敌范围覆盖整个测试场景，所以无论玩家在哪都会持续挥刀。
    detectionRange_ = 1200.0F;
    isFacingRight_ = true; // 放在场景左侧，面朝右边的玩家
}
