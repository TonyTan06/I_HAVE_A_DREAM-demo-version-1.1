#pragma once

#include "engine/state_machine.h"

// UIPage 描述当前显示在最上层的界面页面，由 GameEngine 的 UIPageStack 管理。
// 页面按栈保存：根页面（主菜单、暂停菜单、结算、死亡页面）会替换整个栈，
// 设置页、确认页叠在根页面上，返回时回到原来的页面。详见 engine/state.md。
enum class UIPage {
    None,      // 没有页面：正在游玩，只显示游戏画面和 HUD
    MainMenu,  // 主菜单（AppState::MainMenu 时显示）
    PauseMenu, // 暂停菜单：打开期间请求 PauseReason::PauseMenu
    Settings,  // 设置：可从主菜单或暂停菜单进入，返回原页面
    Results,   // 结算页面：预留，胜利条件确定后再做页面
    Defeat,    // 死亡页面：不能用 Esc 关闭
    Confirm    // 通用"是 / 否"确认页：叠在暂停菜单或死亡页面上，Esc = 否
};

// 根页面：用 UIPageStack::open() 打开，打开时清空原来的整个栈。
constexpr bool isRootUIPage(UIPage page) {
    return page == UIPage::MainMenu || page == UIPage::PauseMenu ||
        page == UIPage::Results || page == UIPage::Defeat;
}

// 允许叠在 parent 之上的子页面；未列出的组合全部拒绝。
constexpr bool isAllowedUIPagePush(UIPage parent, UIPage child) {
    switch (child) {
        case UIPage::Settings:
            return parent == UIPage::MainMenu || parent == UIPage::PauseMenu;
        case UIPage::Confirm:
            return parent == UIPage::PauseMenu || parent == UIPage::Defeat;
        case UIPage::None:
        case UIPage::MainMenu:
        case UIPage::PauseMenu:
        case UIPage::Results:
        case UIPage::Defeat:
            return false;
    }
    return false;
}

// 按 Esc（取消）时该页面能否关闭或返回上一页。
// 主菜单是最底层，死亡页面必须做出选择，结算页面暂定也必须做出选择。
// 确认页按 Esc 等于选"否"，回到下面的页面。
constexpr bool canCancelUIPage(UIPage page) {
    return page == UIPage::PauseMenu || page == UIPage::Settings ||
        page == UIPage::Confirm;
}

using UIPageChangedEvent = StateChangedEvent<UIPage>;
