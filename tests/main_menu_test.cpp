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

TEST(MainMenuTest, OpensWithFirstButtonSelected) {
    MainMenu menu;
    menu.open();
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
    EXPECT_EQ(menu.getVisibleFeedback(), "main_menu.level_select_coming_soon");

    // 提示 2 秒后消失。
    menu.handleInput(PauseMenuInput{}, 2.1F);
    EXPECT_TRUE(menu.getVisibleFeedback().empty());
}

TEST(MainMenuTest, TrainingStartsTheTestScene) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(1)), MainMenuAction::StartTraining);
}

TEST(MainMenuTest, SettingsButtonAsksToOpenTheSharedSettingsPage) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(2)), MainMenuAction::OpenSettings);
    // 选中项保持在 SETTINGS，从设置页返回时仍停在这里。
    EXPECT_EQ(menu.getSelectedOptionIndex(), 2);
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

TEST(MainMenuTest, EscapeDoesNothing) {
    MainMenu menu;
    menu.handleInput(activate(2));
    EXPECT_EQ(menu.handleInput(escape()), MainMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 2);
}

TEST(MainMenuTest, OutOfRangeClickIsIgnored) {
    MainMenu menu;
    EXPECT_EQ(menu.handleInput(activate(4)), MainMenuAction::None);
    EXPECT_EQ(menu.handleInput(activate(-1)), MainMenuAction::None);
}

TEST(MainMenuTest, HoverSelectsButton) {
    MainMenu menu;
    PauseMenuInput input;
    input.hoveredOption = 3;
    EXPECT_EQ(menu.handleInput(input), MainMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 3);
}

TEST(MainMenuTest, ReopeningResetsSelection) {
    MainMenu menu;
    menu.handleInput(activate(2));
    menu.open();
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}
