#pragma once

#include "engine/state_machine.h"

// LevelState 描述当前关卡的进度与结果，由各关卡场景拥有。
// 每个关卡的胜负条件不同，因此不放在 GameEngine 中。
enum class LevelState {
    Preparing,  // 场景已创建，正在准备开局、布置角色或倒计时
    InProgress, // 关卡正式进行中
    Victory,    // 已达成胜利条件
    Defeat      // 已达成失败条件
};

// LevelState 允许的转换；未列出的切换全部拒绝。
constexpr bool isAllowedLevelTransition(LevelState from, LevelState to) {
    switch (from) {
        case LevelState::Preparing:
            return to == LevelState::InProgress;
        case LevelState::InProgress:
            return to == LevelState::Victory || to == LevelState::Defeat;
        case LevelState::Victory:
        case LevelState::Defeat:
            // 重开本关或进入下一关时回到准备阶段。
            return to == LevelState::Preparing;
    }
    return false;
}

using LevelStateChangedEvent = StateChangedEvent<LevelState>;

class LevelStateMachine : public StateMachine<LevelState> {
public:
    explicit LevelStateMachine(LevelState initialState = LevelState::Preparing)
        : StateMachine<LevelState>(initialState, &isAllowedLevelTransition) {
    }
};
