#pragma once

#include "engine/app_state.h"
#include "engine/defeat_menu.h"
#include "engine/main_menu.h"
#include "engine/pause_controller.h"
#include "engine/pause_menu.h"

#include <memory>

class Scene;

// GameEngine 管理窗口、主循环和当前场景的生命周期。
// 具体游戏规则由注入的 Scene 实现。
class GameEngine {
public:
    explicit GameEngine(std::unique_ptr<Scene> initialScene);
    ~GameEngine();

    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    int run();
    bool hasScene() const;
    bool isRunning() const;
    AppState getAppState() const;
    bool isPaused() const;
    // 外部系统可查询和订阅，但不能通过 GameEngine 返回值切换状态。
    const AppStateMachine& getAppStateMachine() const;

    // 本帧是否推进场景：只有在游戏中且没有任何暂停来源时才更新。
    static bool shouldUpdateScene(AppState appState, bool isPaused);

private:
    std::unique_ptr<Scene> currentScene_;
    AppStateMachine appState_;
    PauseController pause_;
    PauseMenu pauseMenu_;
    MainMenu mainMenu_;
    DefeatMenu defeatMenu_;
    bool defeatMenuOpen_; // 当前场景失败后显示死亡页面，直到玩家选择继续或退出
    bool windowInitialized_;
    bool running_;

    bool initializeWindow();
    void openPauseMenu();
    void handleMainMenuAction(MainMenuAction action);
    // 主页面"训练"：加载当前场景并进入游戏。
    void startScene();
    void handlePauseMenuAction(PauseMenuAction action);
    void handleDefeatMenuAction(DefeatMenuAction action);
    // 保存成功时结束主循环并返回 true；失败时保持运行。
    bool saveAndExit();
    void shutdown();
};
