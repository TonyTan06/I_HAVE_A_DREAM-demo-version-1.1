#include "engine/page_pause_sync.h"
#include "engine/ui_page_stack.h"
#include "state_listener_helpers.h"

#include <gtest/gtest.h>

#include <array>

namespace {

constexpr std::array<UIPage, 7> ALL_PAGES{
    UIPage::None, UIPage::MainMenu, UIPage::PauseMenu,
    UIPage::Settings, UIPage::Results, UIPage::Defeat, UIPage::Confirm};

} // namespace

TEST(UIPageTest, RootPagesAndPushRulesMatchTheDesign) {
    EXPECT_FALSE(isRootUIPage(UIPage::None));
    EXPECT_TRUE(isRootUIPage(UIPage::MainMenu));
    EXPECT_TRUE(isRootUIPage(UIPage::PauseMenu));
    EXPECT_FALSE(isRootUIPage(UIPage::Settings));
    EXPECT_TRUE(isRootUIPage(UIPage::Results));
    EXPECT_TRUE(isRootUIPage(UIPage::Defeat));
    EXPECT_FALSE(isRootUIPage(UIPage::Confirm));

    for (const UIPage parent : ALL_PAGES) {
        for (const UIPage child : ALL_PAGES) {
            const bool expected =
                (child == UIPage::Settings &&
                 (parent == UIPage::MainMenu ||
                  parent == UIPage::PauseMenu)) ||
                (child == UIPage::Confirm &&
                 (parent == UIPage::PauseMenu || parent == UIPage::Defeat));
            EXPECT_EQ(isAllowedUIPagePush(parent, child), expected)
                << "parent " << static_cast<int>(parent)
                << " child " << static_cast<int>(child);
        }
    }
}

TEST(UIPageTest, OnlyPauseMenuSettingsAndConfirmCanBeCancelled) {
    for (const UIPage page : ALL_PAGES) {
        const bool expected = page == UIPage::PauseMenu ||
            page == UIPage::Settings || page == UIPage::Confirm;
        EXPECT_EQ(canCancelUIPage(page), expected)
            << "page " << static_cast<int>(page);
    }
}

TEST(UIPageStackTest, StartsEmptyWithNoPage) {
    UIPageStack pages;
    EXPECT_TRUE(pages.isEmpty());
    EXPECT_EQ(pages.current(), UIPage::None);
    EXPECT_EQ(pages.parent(), UIPage::None);
    EXPECT_FALSE(pages.back());
}

TEST(UIPageStackTest, SettingsReturnsToThePageThatOpenedIt) {
    UIPageStack pages;
    ASSERT_TRUE(pages.open(UIPage::PauseMenu));
    ASSERT_TRUE(pages.push(UIPage::Settings));
    EXPECT_EQ(pages.current(), UIPage::Settings);
    EXPECT_EQ(pages.parent(), UIPage::PauseMenu);
    EXPECT_TRUE(pages.back());
    EXPECT_EQ(pages.current(), UIPage::PauseMenu);

    ASSERT_TRUE(pages.open(UIPage::MainMenu));
    ASSERT_TRUE(pages.push(UIPage::Settings));
    EXPECT_TRUE(pages.back());
    EXPECT_EQ(pages.current(), UIPage::MainMenu);
}

TEST(UIPageStackTest, OpeningARootPageReplacesTheWholeStack) {
    UIPageStack pages;
    pages.open(UIPage::PauseMenu);
    pages.push(UIPage::Settings);

    EXPECT_TRUE(pages.open(UIPage::Defeat));
    EXPECT_EQ(pages.depth(), 1U);
    EXPECT_EQ(pages.current(), UIPage::Defeat);
    EXPECT_FALSE(pages.contains(UIPage::PauseMenu));
}

TEST(UIPageStackTest, RejectsInvalidOpenAndPush) {
    UIPageStack pages;
    EXPECT_FALSE(pages.open(UIPage::Settings));
    EXPECT_FALSE(pages.open(UIPage::None));
    EXPECT_FALSE(pages.push(UIPage::Settings)); // 没有父页面
    EXPECT_TRUE(pages.isEmpty());

    pages.open(UIPage::Defeat);
    EXPECT_FALSE(pages.push(UIPage::Settings));
    pages.open(UIPage::PauseMenu);
    pages.push(UIPage::Settings);
    EXPECT_FALSE(pages.push(UIPage::Settings)); // 不能重复叠设置页
    EXPECT_EQ(pages.depth(), 2U);
}

TEST(UIPageStackTest, CancelFollowsCanCancelRules) {
    UIPageStack pages;
    pages.open(UIPage::MainMenu);
    EXPECT_FALSE(pages.cancel());
    EXPECT_EQ(pages.current(), UIPage::MainMenu);

    pages.push(UIPage::Settings);
    EXPECT_TRUE(pages.cancel());
    EXPECT_EQ(pages.current(), UIPage::MainMenu);

    pages.open(UIPage::PauseMenu);
    EXPECT_TRUE(pages.cancel());
    EXPECT_EQ(pages.current(), UIPage::None);

    pages.open(UIPage::Defeat);
    EXPECT_FALSE(pages.cancel());
    EXPECT_EQ(pages.current(), UIPage::Defeat);
}

TEST(UIPageStackTest, NotifiesOnlyWhenTheTopPageChanges) {
    UIPageStack pages;
    UIPageChangedEvent event{UIPage::None, UIPage::None};
    int count = 0;
    const UIPageStack::ListenerId id = pages.addPageChangedListener(
        StateChangeRecorder<UIPage>{event, count});

    pages.open(UIPage::PauseMenu);
    EXPECT_EQ(count, 1);
    EXPECT_EQ(event.previousState, UIPage::None);
    EXPECT_EQ(event.currentState, UIPage::PauseMenu);

    pages.open(UIPage::PauseMenu); // 最上层没变
    EXPECT_EQ(count, 1);

    pages.push(UIPage::Settings);
    pages.closeAll();
    EXPECT_EQ(count, 3);
    EXPECT_EQ(event.previousState, UIPage::Settings);
    EXPECT_EQ(event.currentState, UIPage::None);

    EXPECT_TRUE(pages.removePageChangedListener(id));
}

TEST(PagePauseSyncTest, PauseMenuOnTheStackKeepsTheGamePaused) {
    UIPageStack pages;
    PauseController pause;
    pages.addPageChangedListener(PauseFollowsPages{pause, pages});

    pages.open(UIPage::PauseMenu);
    EXPECT_TRUE(pause.isPausedBy(PauseReason::PauseMenu));

    // 设置页叠在暂停菜单上时仍然暂停。
    pages.push(UIPage::Settings);
    EXPECT_TRUE(pause.isPausedBy(PauseReason::PauseMenu));
    pages.back();
    EXPECT_TRUE(pause.isPausedBy(PauseReason::PauseMenu));

    pages.closeAll();
    EXPECT_FALSE(pause.isPaused());
}

TEST(PagePauseSyncTest, ReplacingPauseMenuReleasesOnlyItsOwnReason) {
    UIPageStack pages;
    PauseController pause;
    pages.addPageChangedListener(PauseFollowsPages{pause, pages});
    pause.request(PauseReason::SystemDialog);

    pages.open(UIPage::PauseMenu);
    pages.push(UIPage::Settings);
    pages.open(UIPage::MainMenu); // 返回主菜单
    EXPECT_FALSE(pause.isPausedBy(PauseReason::PauseMenu));
    EXPECT_TRUE(pause.isPausedBy(PauseReason::SystemDialog));
}

TEST(UIPageStackTest, ConfirmStacksOnPauseMenuOrDefeatAndEscapeGoesBack) {
    UIPageStack pages;
    PauseController pause;
    pages.addPageChangedListener(PauseFollowsPages{pause, pages});

    ASSERT_TRUE(pages.open(UIPage::PauseMenu));
    ASSERT_TRUE(pages.push(UIPage::Confirm));
    EXPECT_EQ(pages.current(), UIPage::Confirm);
    EXPECT_EQ(pages.parent(), UIPage::PauseMenu);
    // 确认页打开期间暂停菜单仍在栈里，游戏保持暂停。
    EXPECT_TRUE(pause.isPaused());
    // 确认页上不能再叠确认页或设置页。
    EXPECT_FALSE(pages.push(UIPage::Confirm));
    EXPECT_FALSE(pages.push(UIPage::Settings));
    EXPECT_TRUE(pages.cancel());
    EXPECT_EQ(pages.current(), UIPage::PauseMenu);
    EXPECT_TRUE(pause.isPaused());

    ASSERT_TRUE(pages.open(UIPage::Defeat));
    ASSERT_TRUE(pages.push(UIPage::Confirm));
    EXPECT_TRUE(pages.cancel());
    EXPECT_EQ(pages.current(), UIPage::Defeat);
    // 死亡页面本身不能用 Esc 关闭。
    EXPECT_FALSE(pages.cancel());
}

TEST(UIPageStackTest, ConfirmCannotOpenOnMainMenuSettingsOrGameplay) {
    UIPageStack pages;
    EXPECT_FALSE(pages.push(UIPage::Confirm));
    ASSERT_TRUE(pages.open(UIPage::MainMenu));
    EXPECT_FALSE(pages.push(UIPage::Confirm));
    ASSERT_TRUE(pages.push(UIPage::Settings));
    EXPECT_FALSE(pages.push(UIPage::Confirm));
    EXPECT_FALSE(pages.open(UIPage::Confirm));
}
