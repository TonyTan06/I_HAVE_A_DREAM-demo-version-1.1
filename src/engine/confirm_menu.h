#pragma once

#include "engine/pause_menu.h"
#include "rendering/ui_text.h"

#include <string>

enum class ConfirmMenuAction {
    None,
    Yes, // 选"是"：由打开确认页的一方执行要确认的动作
    No   // 选"否"或按 Esc：回到下面的页面，什么都不做
};

// 通用"是 / 否"确认页（UIPage::Confirm）。页面本身不知道要确认的是什么动作，
// 只显示调用方传入的标题和说明（语言 key），并返回玩家的选择；
// 选"是"之后做什么由 GameEngine 根据自己记下的待确认动作决定。
// 为了防止误按，打开时默认选中"否"。
// 输入沿用设备无关的 PauseMenuInput，方便无窗口测试。
class ConfirmMenu {
public:
    ConfirmMenu();

    // titleKey：问题（例如"返回主菜单？"）；messageKey：补充说明，可为空字符串。
    void open(const std::string& titleKey, const std::string& messageKey);
    ConfirmMenuAction updateFromDevices(float deltaTime);
    ConfirmMenuAction handleInput(
        const PauseMenuInput& input, float deltaTime = 0.0F);
    // 以半透明面板覆盖在下层页面（暂停菜单或死亡页面）之上。
    void draw(const UiText& text) const;

    int getSelectedOptionIndex() const;
    const std::string& getTitleKey() const;
    const std::string& getMessageKey() const;

    static constexpr int OPTION_COUNT = 2;
    static constexpr int YES_OPTION = 0;
    static constexpr int NO_OPTION = 1;

private:
    int selectedOptionIndex_;
    std::string titleKey_;
    std::string messageKey_;
    float previousMouseX_;
    float previousMouseY_;
    bool hasPreviousMousePosition_;

    ConfirmMenuAction activateSelectedOption() const;
};
