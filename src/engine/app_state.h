#pragma once

#include "engine/state_machine.h"

// AppState 描述整个程序当前所处的阶段，由 GameEngine 拥有。
// 暂停不是 AppState：暂停时仍是 InGame，由 PauseController 单独管理。
// 关卡胜负由各场景的 LevelState 管理，详见 engine/state.md。
enum class AppState {
    Booting,  // 初始化窗口、引擎和基础系统
    MainMenu, // 主页面（启动后进入，见 engine/main_menu.h）
    Loading,  // 加载存档、关卡或切换场景
    InGame,   // 已进入游戏，包含游玩、剧情和结算
    Exiting   // 释放资源并退出，终态
};

// AppState 允许的转换；未列出的切换全部拒绝。
constexpr bool isAllowedAppTransition(AppState from, AppState to) {
    switch (from) {
        case AppState::Booting:
            return to == AppState::MainMenu || to == AppState::Loading ||
                to == AppState::Exiting;
        case AppState::MainMenu:
            return to == AppState::Loading || to == AppState::Exiting;
        case AppState::Loading:
            return to == AppState::InGame || to == AppState::MainMenu ||
                to == AppState::Exiting;
        case AppState::InGame:
            return to == AppState::Loading || to == AppState::MainMenu ||
                to == AppState::Exiting;
        case AppState::Exiting:
            return false;
    }
    return false;
}

using AppStateChangedEvent = StateChangedEvent<AppState>;

class AppStateMachine : public StateMachine<AppState> {
public:
    explicit AppStateMachine(AppState initialState = AppState::Booting)
        : StateMachine<AppState>(initialState, &isAllowedAppTransition) {
    }
};
