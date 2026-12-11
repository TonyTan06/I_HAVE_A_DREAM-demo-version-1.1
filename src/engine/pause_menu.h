#pragma once

#include "rendering/ui_text.h"

#include <string>

enum class PauseMenuAction {
    None,
    Resume,           // 继续游戏（按钮或 Esc）
    OpenSettings,     // 由 GameEngine 在页面栈上叠一层 UIPage::Settings
    Save,
    ReturnToMainMenu, // 返回主菜单，具体流程见 GameEngine::returnToMainMenu()
    SaveAndExit
};

// 与具体设备无关的一帧菜单输入，方便后续接入手柄并进行无窗口测试。
struct PauseMenuInput {
    bool cancelPressed = false;
    bool previousPressed = false;
    bool nextPressed = false;
    bool confirmPressed = false;
    int hoveredOption = -1;
    int activatedOption = -1;
};

// 暂停菜单页面（UIPage::PauseMenu）的选项和反馈；绘制时覆盖在仍然可见的游戏场景上。
// 设置页已拆成共用的 SettingsMenu，由 UIPageStack 管理返回关系。
class PauseMenu {
public:
    PauseMenu();

    void open();
    PauseMenuAction updateFromDevices(float deltaTime);
    PauseMenuAction handleInput(
        const PauseMenuInput& input, float deltaTime = 0.0F);
    void draw(const UiText& text) const;
    void showSaveResult(bool success);

    int getSelectedOptionIndex() const;
    static constexpr int OPTION_COUNT = 5;

private:
    int selectedOptionIndex_;
    std::string feedbackMessage_; // 语言 key
    float feedbackRemainingTime_;
    bool feedbackIsSuccess_;
    float previousMouseX_;
    float previousMouseY_;
    bool hasPreviousMousePosition_;

    PauseMenuAction activateSelectedOption() const;
};
