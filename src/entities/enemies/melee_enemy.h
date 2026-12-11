#pragma once

#include "entities/enemies/training_enemy.h"

// 近战敌人：站在原地，每隔 ATTACK_INTERVAL 秒向面朝方向挥一次刀。
// 刀刃碰到玩家才造成伤害；目前没有 AI，不会移动或转身。
// 仅供测试场景使用，连续 5 秒没受伤会回满血（见 TrainingEnemy）。
class MeleeEnemy final : public TrainingEnemy {
public:
    MeleeEnemy();

    static constexpr float HITBOX_WIDTH = 48.0F;
    static constexpr float HITBOX_HEIGHT = 96.0F;
    static constexpr int BASE_HEALTH = 3;
    static constexpr float ATTACK_INTERVAL = 0.1F; // 测试受击硬直用：硬直 0.3 秒内应该停手
    static constexpr float MELEE_RANGE = 48.0F;
};
