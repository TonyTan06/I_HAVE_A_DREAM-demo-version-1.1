#pragma once

#include "engine/app_state.h"
#include "engine/confirm_menu.h"
#include "engine/defeat_menu.h"
#include "engine/main_menu.h"
#include "engine/pause_controller.h"
#include "engine/pause_menu.h"
#include "engine/settings_menu.h"
#include "engine/ui_page_stack.h"
#include "localization/localization.h"
#include "rendering/ui_text.h"
#include "systems/settings_store.h"

#include <filesystem>
#include <string>
#include <vector>

#include <memory>

class Scene;

// 需要玩家在确认页（UIPage::Confirm）选"是"才执行的动作。
// 以后有新的需要确认的操作时，在这里加一项，并在
// GameEngine::requestConfirm() / handleConfirmMenuAction() 里各加一个分支。
enum class ConfirmRequest {
    None,
    ReturnToMainMenu, // 暂停菜单"返回主菜单"
    SaveAndExit       // 暂停菜单或死亡页面"保存并退出"
};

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
    // 当前显示的页面；外部只能查询和订阅页面变化。
    UIPage getCurrentPage() const;
    const UIPageStack& getPageStack() const;
    // 当前语言（lang/<code>.json 的 code），供外部查询。
    const Localization& getLocalization() const;

    // 本帧是否推进场景：只有在游戏中、没有任何暂停来源、也没有打开页面时才更新。
    static bool shouldUpdateScene(
        AppState appState, bool isPaused, UIPage currentPage);
    // 本帧是否要打开死亡页面：在游戏中、场景判定失败、且栈里还没有死亡页面
    // （死亡页面上叠着确认页时也算已经打开，不能重复打开把确认页冲掉）。
    static bool shouldOpenDefeatPage(
        AppState appState, bool sceneDefeated, const UIPageStack& pages);

private:
    std::unique_ptr<Scene> currentScene_;
    AppStateMachine appState_;
    PauseController pause_;
    UIPageStack pages_;
    PauseMenu pauseMenu_;
    MainMenu mainMenu_;
    SettingsMenu settingsMenu_;
    DefeatMenu defeatMenu_;
    ConfirmMenu confirmMenu_;
    ConfirmRequest pendingConfirm_; // 确认页打开期间等待确认的动作
    Localization localization_;
    UiText uiText_; // 引用 localization_，必须声明在它后面
    std::filesystem::path languageDirectory_;
    std::vector<LanguageInfo> languages_;
    GameSettings settings_;
    bool windowInitialized_;
    bool running_;

    bool initializeWindow();
    // 读取 settings.json；文件不存在时使用默认设置。需要在窗口创建之后调用。
    void loadSettings();
    // 把读到的设置应用到窗口（目前只有全屏）。
    void applyWindowSettings();
    // 把 settings_ 写入 settings.json，失败时只打日志。
    void saveSettings() const;
    // 设置页"全屏"：切换全屏并写入 settings.json。
    void toggleFullscreen();
    // 读取 lang/ 里的语言文件（按 settings_.language），并按所有语言用到的字生成字体。
    void loadLanguageResources();
    // 设置页"语言"：切换到下一种语言并写入 settings.json。
    void switchToNextLanguage();
    std::string getCurrentLanguageName() const;
    void openMainMenu();
    void openPauseMenu();
    void openSettings();
    void openDefeatPage();
    // 在当前页面（暂停菜单或死亡页面）上叠一层确认页，记下待确认的动作。
    void requestConfirm(ConfirmRequest request);
    // 处理当前最上层页面本帧的输入。
    void updateCurrentPage(float deltaTime);
    // 从下到上绘制页面栈中的所有页面（例如暂停菜单之上的设置页）。
    void drawPages() const;
    void handleMainMenuAction(MainMenuAction action);
    // 主页面"训练"：加载当前场景并进入游戏。
    void startScene();
    void handlePauseMenuAction(PauseMenuAction action);
    void handleSettingsMenuAction(SettingsMenuAction action);
    void handleDefeatMenuAction(DefeatMenuAction action);
    void handleConfirmMenuAction(ConfirmMenuAction action);
    // 确认页选"是"后执行待确认的动作。
    void runConfirmedRequest(ConfirmRequest request);
    // 确认后"返回主菜单"：InGame -> MainMenu。以后放弃本关进度（重置关卡）等
    // 流程在这里扩展。
    void returnToMainMenu();
    // 确认后"保存并退出"失败时，回到原页面并在原页面上显示保存失败。
    void showSaveFailedOnCurrentPage();
    // 保存成功时结束主循环并返回 true；失败时保持运行。
    bool saveAndExit();
    void shutdown();
};
