#pragma once

#include "entities/enemies/training_enemy.h"

// 远程敌人：站在原地，每隔 1 秒向面朝方向发射一枚子弹。
// 只要玩家在索敌范围内就持续开火，子弹最远飞 RANGED_RANGE；目前没有 AI，不会移动或转身。
// 仅供测试场景使用，连续 5 秒没受伤会回满血（见 TrainingEnemy）。
class RangedEnemy final : public TrainingEnemy {
public:
    RangedEnemy();

    static constexpr float HITBOX_WIDTH = 48.0F;
    static constexpr float HITBOX_HEIGHT = 96.0F;
    static constexpr int BASE_HEALTH = 3;
    static constexpr float ATTACK_INTERVAL = 2.0F;
    static constexpr float RANGED_RANGE = 250.0F; // 子弹飞行距离
};
