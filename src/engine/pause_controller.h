#pragma once

#include <cstdint>

// 暂停来源：每个来源独立请求和解除，全部解除后才继续游戏。
enum class PauseReason : std::uint8_t {
    PauseMenu,       // 玩家打开暂停菜单（目前窗口失焦也走这里）
    WindowFocusLost, // 预留：不弹菜单的失焦暂停
    SystemDialog     // 预留：控制器断开等系统提示
};

// 管理暂停状态：独立于 AppState 和 LevelState，暂停期间二者保持不变。
class PauseController {
public:
    // 同一来源重复请求只记一次。
    void request(PauseReason reason);
    // 只解除该来源；其他来源仍在时保持暂停。
    void release(PauseReason reason);
    void releaseAll();

    bool isPaused() const;
    bool isPausedBy(PauseReason reason) const;

private:
    std::uint8_t activeReasons_ = 0;

    static std::uint8_t toMask(PauseReason reason);
};
