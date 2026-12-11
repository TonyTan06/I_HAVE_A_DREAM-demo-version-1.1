#pragma once

#include "engine/pause_menu.h"
#include "rendering/ui_text.h"

#include <string>

enum class SettingsMenuAction {
    None,
    ToggleFullscreen,
    NextLanguage, // 切换到 lang/ 里的下一种语言，并写入 settings.json
    Back // BACK 按钮或 Esc：返回打开设置之前的页面
};

// 设置页（UIPage::Settings）：主菜单和暂停菜单共用同一个页面，
// 返回哪一页由 UIPageStack 决定，这里只负责选项：全屏、语言、返回。
// 输入沿用设备无关的 PauseMenuInput，方便无窗口测试。
class SettingsMenu {
public:
    SettingsMenu();

    void open();
    SettingsMenuAction updateFromDevices(float deltaTime);
    SettingsMenuAction handleInput(
        const PauseMenuInput& input, float deltaTime = 0.0F);
    // 以半透明面板覆盖在下层页面（主菜单或游戏画面）之上。
    // languageName 是当前语言文件里 "language.name" 的值（例如 "中文"）。
    void draw(
        const UiText& text, bool isFullscreen,
        const std::string& languageName) const;

    int getSelectedOptionIndex() const;
    static constexpr int OPTION_COUNT = 3;

private:
    int selectedOptionIndex_;
    float previousMouseX_;
    float previousMouseY_;
    bool hasPreviousMousePosition_;

    SettingsMenuAction activateSelectedOption() const;
};
