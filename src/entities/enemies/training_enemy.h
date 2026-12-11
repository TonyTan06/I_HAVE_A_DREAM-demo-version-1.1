#pragma once

#include "entities/enemy.h"

#include <string>

// 仅供测试场景使用的敌人基类（不是正式关卡的敌人）：
// 连续 FULL_HEAL_DELAY 秒没有受到伤害，就恢复全部血量，方便反复测试伤害。
class TrainingEnemy : public Enemy {
public:
    void update(float deltaTime, float worldGravity) override;
    void takeDamage() override;
    void takeTrueDamage() override;

    float getTimeSinceLastDamage() const; // 距离上次受到伤害的时间，单位：秒

    static constexpr float FULL_HEAL_DELAY = 5.0F;

protected:
    explicit TrainingEnemy(std::string name);

private:
    float timeSinceLastDamage_;

    // 伤害调用后，只有真的掉了血或护盾才重新计时（无敌期间的攻击不算）。
    void restartHealTimerIfDamaged(int healthBefore, int shieldBefore);
};
