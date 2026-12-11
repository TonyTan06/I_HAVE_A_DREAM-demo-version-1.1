#pragma once

#include "engine/ui_page.h"

#include <cstddef>
#include <vector>

// 页面栈：保存从根页面到当前页面的完整路径，用来记住"返回原页面"的关系。
// 例如：PauseMenu → Settings，返回时回到 PauseMenu；
//      MainMenu → Settings，返回时回到 MainMenu。
// 最上层页面变化时通过内部的 StateMachine<UIPage> 通知监听者。
// 栈为空时当前页面是 UIPage::None。
class UIPageStack {
public:
    using ListenerId = StateMachine<UIPage>::ListenerId;
    using Listener = StateMachine<UIPage>::StateChangedListener;

    UIPageStack();

    // 打开根页面并清空原来的栈；不是根页面时返回 false。
    bool open(UIPage rootPage);
    // 在当前页面上叠一层子页面；规则见 isAllowedUIPagePush()。
    bool push(UIPage page);
    // 关闭最上层页面，回到上一页；栈为空时返回 false。
    bool back();
    // 按 Esc：当前页面允许取消时才 back()。
    bool cancel();
    // 关闭全部页面，回到游玩画面（UIPage::None）。
    void closeAll();

    UIPage current() const;
    // 当前页面下面那一层；没有时返回 UIPage::None。
    UIPage parent() const;
    bool contains(UIPage page) const;
    bool isEmpty() const;
    std::size_t depth() const;
    // 从最底层到最上层的页面，用于按顺序绘制。
    const std::vector<UIPage>& getPages() const;

    // 只能订阅，不能通过它切换页面。
    ListenerId addPageChangedListener(Listener listener) const;
    bool removePageChangedListener(ListenerId listenerId) const;

private:
    std::vector<UIPage> pages_;
    StateMachine<UIPage> currentPage_;

    void notifyCurrentPage();
};
