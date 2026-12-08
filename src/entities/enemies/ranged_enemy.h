#pragma once

#include "entities/enemy.h"

// 远程敌人：站在原地，每隔 1 秒向面朝方向发射一枚子弹。
// 子弹最远飞行距离由 GameWorld 的弹道上限决定；目前没有 AI，不会移动或转身。
class RangedEnemy final : public Enemy {
public:
    RangedEnemy();

    static constexpr float HITBOX_WIDTH = 48.0F;
    static constexpr float HITBOX_HEIGHT = 96.0F;
    static constexpr int BASE_HEALTH = 3;
    static constexpr float ATTACK_INTERVAL = 1.0F;
};
