#pragma once

#include "engine/pause_controller.h"
#include "engine/ui_page_stack.h"

// 让 PauseReason::PauseMenu 跟随页面栈：栈里有暂停菜单（包括叠在它上面的设置页）
// 时请求暂停，暂停菜单被关闭或被其他根页面替换时解除。
// GameEngine 把它注册为 UIPageStack 的监听者，不需要手动 request / release。
inline void syncPauseWithPages(
    PauseController& pause, const UIPageStack& pages) {
    if (pages.contains(UIPage::PauseMenu)) {
        pause.request(PauseReason::PauseMenu);
    } else {
        pause.release(PauseReason::PauseMenu);
    }
}

struct PauseFollowsPages {
    PauseController& pause;
    const UIPageStack& pages;

    void operator()(const UIPageChangedEvent&) const {
        syncPauseWithPages(pause, pages);
    }
};
