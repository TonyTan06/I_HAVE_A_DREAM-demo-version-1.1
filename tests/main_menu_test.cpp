#include "engine/main_menu.h"

#include <gtest/gtest.h>

namespace {

PauseMenuInput activate(int optionIndex) {
    PauseMenuInput input;
    input.activatedOption = optionIndex;
    return input;
}

PauseMenuInput escape() {
    PauseMenuInput input;
    input.cancelPressed = true;
    return input;
}

} // namespace

TEST(MainMenuTest, OpensOnMainPageWithFirstButtonSelected) {
    MainMenu menu;
    menu.open();
    EXPECT_EQ(menu.getPage(), MainMenuPage::Main);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
    EXPECT_FALSE(menu.hasBackgroundImage());
}

TEST(MainMenuTest, KeyboardSelectionWrapsAround) {
    MainMenu menu;
    PauseMenuInput input;
    input.previousPressed = true;
    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), MainMenu::MAIN_OPTION_COUNT - 1);

    input.previousPressed = false;
    input.nextPressed = true;
    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}

TEST(MainMenuTest, SelectLevelIsClickableAndShowsComingSoon) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(0)), MainMenuAction::SelectLevel);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Main);
    EXPECT_FALSE(menu.getVisibleFeedback().empty());

    // 提示 2 秒后消失。
    menu.handleInput(PauseMenuInput{}, 2.1F);
    EXPECT_TRUE(menu.getVisibleFeedback().empty());
}

TEST(MainMenuTest, TrainingStartsTheTestScene) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(1)), MainMenuAction::StartTraining);
}

TEST(MainMenuTest, QuitButtonQuits) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(3)), MainMenuAction::Quit);
}

TEST(MainMenuTest, ConfirmActivatesSelectedButton) {
    MainMenu menu;
    PauseMenuInput input;
    input.nextPressed = true;
    menu.handleInput(input);

    PauseMenuInput confirm;
    confirm.confirmPressed = true;
    EXPECT_EQ(menu.handleInput(confirm), MainMenuAction::StartTraining);
}

TEST(MainMenuTest, OptionsPageOnlyHasFullscreenAndBack) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(2)), MainMenuAction::None);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Options);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
    EXPECT_EQ(MainMenu::OPTIONS_OPTION_COUNT, 2);

    EXPECT_EQ(menu.handleInput(activate(0)), MainMenuAction::ToggleFullscreen);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Options);
}

TEST(MainMenuTest, BackReturnsToMainWithOptionsSelected) {
    MainMenu menu;
    menu.handleInput(activate(2));
    EXPECT_EQ(menu.handleInput(activate(1)), MainMenuAction::None);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Main);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 2);
}

TEST(MainMenuTest, EscapeLeavesOptionsButDoesNothingOnMainPage) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(escape()), MainMenuAction::None);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Main);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);

    menu.handleInput(activate(2));
    EXPECT_EQ(menu.handleInput(escape()), MainMenuAction::None);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Main);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 2);
}

TEST(MainMenuTest, OutOfRangeClickIsIgnored) {
    MainMenu menu;
    menu.handleInput(activate(2));
    // 选项页只有 2 个按钮，点第 4 个位置不应触发主页面的"退出"。
    EXPECT_EQ(menu.handleInput(activate(3)), MainMenuAction::None);
    EXPECT_EQ(menu.getPage(), MainMenuPage::Options);
}

TEST(MainMenuTest, HoverSelectsButton) {
    MainMenu menu;
    PauseMenuInput input;
    input.hoveredOption = 3;
    EXPECT_EQ(menu.handleInput(input), MainMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 3);
}

TEST(MainMenuTest, ReopeningResetsToMainPage) {
    MainMenu menu;
    menu.handleInput(activate(2));
    menu.open();
    EXPECT_EQ(menu.getPage(), MainMenuPage::Main);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}
