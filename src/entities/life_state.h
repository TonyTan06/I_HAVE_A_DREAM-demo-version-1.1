#pragma once

#include "engine/state_machine.h"

// LifeState 描述实体的生死阶段，由实体自己根据血量和死亡演出计时切换。
// Respawning（复活流程）等有复活动画时再加入。
enum class LifeState {
    Alive, // 存活，可以行动、被选为目标
    Dying, // 死亡演出中：不能行动、不能被选为目标，计时结束后进入 Dead
    Dead   // 死亡演出结束；玩家此时由关卡决定重开或退出
};

// LifeState 允许的转换；未列出的切换全部拒绝。
constexpr bool isAllowedLifeTransition(LifeState from, LifeState to) {
    switch (from) {
        case LifeState::Alive:
            return to == LifeState::Dying;
        case LifeState::Dying:
            return to == LifeState::Dead;
        case LifeState::Dead:
            // 复活只能从死亡演出结束之后开始。
            return to == LifeState::Alive;
    }
    return false;
}

using LifeStateChangedEvent = StateChangedEvent<LifeState>;

class LifeStateMachine : public StateMachine<LifeState> {
public:
    explicit LifeStateMachine(LifeState initialState = LifeState::Alive)
        : StateMachine<LifeState>(initialState, &isAllowedLifeTransition) {
    }
};
