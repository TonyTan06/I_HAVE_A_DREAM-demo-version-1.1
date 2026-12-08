#include "entities/enemies/ranged_enemy.h"

RangedEnemy::RangedEnemy()
    : Enemy("RANGED_ENEMY") {
    health_ = BASE_HEALTH;
    setHitboxSize(HITBOX_WIDTH, HITBOX_HEIGHT);
    rangedAttackInterval_ = ATTACK_INTERVAL;
    meleeAttackRange_ = 0.0F; // 不会近战攻击
    // 索敌和射程都覆盖整个测试场景，所以无论玩家在哪都会持续开火。
    detectionRange_ = 1200.0F;
    rangedAttackRange_ = 1200.0F;
    isFacingRight_ = false; // 放在场景右侧，面朝左边的玩家
}
