#pragma once

#include "engine/pause_menu.h"
#include "rendering/ui_text.h"
#include "raylib.h"

#include <string>

enum class MainMenuAction {
    None,
    SelectLevel,     // 选择关卡：目前可以点击，但还没有后续内容
    StartTraining,   // 训练：进入测试场景
    OpenSettings,    // 设置：由 GameEngine 在页面栈上叠一层 UIPage::Settings
    Quit
};

// 游戏启动后的主页面。背景和按钮目前都是占位符：
// 背景优先加载 BACKGROUND_IMAGE_PATH，没有这张图时画纯色背景并标注"占位"。
// 输入沿用设备无关的 PauseMenuInput，方便无窗口测试。
class MainMenu {
public:
    MainMenu();
    ~MainMenu();

    MainMenu(const MainMenu&) = delete;
    MainMenu& operator=(const MainMenu&) = delete;

    // 需要窗口：尝试加载背景图，失败时保留占位背景。
    void loadAssets();
    // 必须在 CloseWindow 之前调用。
    void unloadAssets();

    void open();
    MainMenuAction updateFromDevices(float deltaTime);
    MainMenuAction handleInput(
        const PauseMenuInput& input, float deltaTime = 0.0F);
    // 文字通过 UiText 按语言 key 取得，见 lang/*.json。
    void draw(const UiText& text) const;

    int getSelectedOptionIndex() const;
    bool hasBackgroundImage() const;
    // 当前仍在显示的提示（语言 key）；没有提示时为空。
    std::string getVisibleFeedback() const;

    static constexpr int MAIN_OPTION_COUNT = 4;
    // 放入这张图就会替换占位背景（相对于可执行文件或工作目录）。
    static constexpr const char* BACKGROUND_IMAGE_PATH =
        "assets/main_menu_background.png";

private:
    int selectedOptionIndex_;
    std::string feedbackMessage_; // 语言 key
    float feedbackRemainingTime_;
    float previousMouseX_;
    float previousMouseY_;
    bool hasPreviousMousePosition_;
    Texture2D background_;
    bool backgroundLoaded_;

    MainMenuAction activateSelectedOption();
    void drawBackground(const UiText& text) const;
};
