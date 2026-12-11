#include "entities/enemies/ranged_enemy.h"

RangedEnemy::RangedEnemy()
    : TrainingEnemy("RANGED_ENEMY") {
    health_ = BASE_HEALTH;
    maxHealth_ = BASE_HEALTH;
    setHitboxSize(HITBOX_WIDTH, HITBOX_HEIGHT);
    rangedAttackInterval_ = ATTACK_INTERVAL;
    meleeAttackRange_ = 0.0F; // 不会近战攻击
    // 索敌范围覆盖整个测试场景，所以无论玩家在哪都会持续开火。
    detectionRange_ = 1200.0F;
    rangedAttackRange_ = RANGED_RANGE;
    isFacingRight_ = false; // 放在场景右侧，面朝左边的玩家
}
