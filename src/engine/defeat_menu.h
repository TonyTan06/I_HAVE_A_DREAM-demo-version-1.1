#pragma once

#include "engine/pause_menu.h"
#include "rendering/ui_text.h"

#include <string>

enum class DefeatMenuAction {
    None,
    Continue,   // 暂时代替"从上一存档点继续"：回到出生点重开本关
    SaveAndExit // 与暂停菜单的 SAVE & QUIT 相同
};

// 主角死亡演出结束后显示的页面。与暂停菜单不同，它不能用 Esc 关闭，
// 玩家必须选择继续或保存退出。输入沿用设备无关的 PauseMenuInput，方便无窗口测试。
class DefeatMenu {
public:
    DefeatMenu();

    void open();
    DefeatMenuAction updateFromDevices(float deltaTime);
    DefeatMenuAction handleInput(
        const PauseMenuInput& input, float deltaTime = 0.0F);
    void draw(const UiText& text) const;
    void showSaveFailed();

    int getSelectedOptionIndex() const;
    static constexpr int OPTION_COUNT = 2;

private:
    int selectedOptionIndex_;
    std::string feedbackMessage_; // 语言 key
    float feedbackRemainingTime_;
    float previousMouseX_;
    float previousMouseY_;
    bool hasPreviousMousePosition_;

    DefeatMenuAction activateSelectedOption() const;
};
