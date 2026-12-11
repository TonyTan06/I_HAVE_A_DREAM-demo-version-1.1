#pragma once

#include "engine/state_machine.h"

// ActionState 描述角色当前执行的动作，同一时间只能有一个。
// 所有动作的持续时间都由角色自己计时。
enum class ActionState {
    None,      // 未执行特殊动作
    Attacking, // 正在攻击（近战或远程），持续一小段时间
    Blocking,  // 正在防御，可抵挡一次攻击
    Dodging,   // 正在闪避，期间无敌
    Hurt       // 受击硬直，短时间无法行动
};

// ActionState 允许的转换；未列出的切换全部拒绝。
// 任何动作都可以直接回到 None，方便复活、进入死亡演出时重置。
constexpr bool isAllowedActionTransition(ActionState from, ActionState to) {
    if (to == ActionState::None) return true;

    switch (from) {
        case ActionState::None:
            return true;
        case ActionState::Attacking:
            // 闪避可以取消攻击后摇；攻击中不能防御。
            return to == ActionState::Dodging || to == ActionState::Hurt;
        case ActionState::Blocking:
            // 防御中按下闪避会立刻闪避；防御中不能攻击。
            return to == ActionState::Dodging || to == ActionState::Hurt;
        case ActionState::Dodging:
            // 闪避期间无敌，不会进入受击；闪避结束后才能防御或攻击。
            return false;
        case ActionState::Hurt:
            return false;
    }
    return false;
}

using ActionStateChangedEvent = StateChangedEvent<ActionState>;

class ActionStateMachine : public StateMachine<ActionState> {
public:
    explicit ActionStateMachine(ActionState initialState = ActionState::None)
        : StateMachine<ActionState>(initialState, &isAllowedActionTransition) {
    }
};
