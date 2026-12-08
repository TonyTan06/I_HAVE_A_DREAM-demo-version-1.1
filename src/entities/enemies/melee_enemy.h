#pragma once

#include "entities/enemy.h"

// 近战敌人：站在原地，每隔 1 秒向面朝方向挥一次刀。
// 刀刃碰到玩家才造成伤害；目前没有 AI，不会移动或转身。
class MeleeEnemy final : public Enemy {
public:
    MeleeEnemy();

    static constexpr float HITBOX_WIDTH = 48.0F;
    static constexpr float HITBOX_HEIGHT = 96.0F;
    static constexpr int BASE_HEALTH = 3;
    static constexpr float ATTACK_INTERVAL = 1.0F;
    static constexpr float MELEE_RANGE = 48.0F;
};
