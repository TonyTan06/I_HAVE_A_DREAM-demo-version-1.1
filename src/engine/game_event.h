#pragma once

// GameEvent 表示已经发生的一次性全局游戏事件。
//
// 与状态的区别：
// AppState / LevelState 等状态 = 游戏持续处于什么阶段（见 engine/state.md）。
// GameEvent = 游戏刚刚发生了什么。
// 例如 LevelState 从 InProgress 变成 Defeat 是状态变化，
// 而 LevelFailed 是这次变化对外广播的一次性事件。
//
// 只有可能被多个高层模块关注的事件才应该放这里。
// CombatSystem / PlayerActionSystem 内部结果继续使用各自的 Result 类型。
enum class GameEvent {
    PlayerDied,
    PlayerRespawned,

    LevelStarted,
    LevelCompleted,
    LevelFailed,

    BossStarted,
    BossDefeated,

    GameCompleted
};
