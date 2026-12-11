#include "engine/confirm_menu.h"

#include <gtest/gtest.h>

TEST(ConfirmMenuTest, OpensWithNoSelectedAndRemembersTexts) {
    ConfirmMenu menu;
    EXPECT_EQ(menu.getSelectedOptionIndex(), ConfirmMenu::NO_OPTION);

    menu.open("confirm.main_menu_title", "confirm.main_menu_message");

    EXPECT_EQ(menu.getSelectedOptionIndex(), ConfirmMenu::NO_OPTION);
    EXPECT_EQ(menu.getTitleKey(), "confirm.main_menu_title");
    EXPECT_EQ(menu.getMessageKey(), "confirm.main_menu_message");
}

TEST(ConfirmMenuTest, EnterRightAfterOpeningAnswersNo) {
    ConfirmMenu menu;
    menu.open("confirm.save_and_quit_title", "");
    PauseMenuInput input;
    input.confirmPressed = true;

    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::No);
}

TEST(ConfirmMenuTest, EscapeAnswersNo) {
    ConfirmMenu menu;
    menu.open("confirm.main_menu_title", "");
    PauseMenuInput input;
    input.cancelPressed = true;
    input.activatedOption = ConfirmMenu::YES_OPTION; // Esc 优先

    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::No);
}

TEST(ConfirmMenuTest, KeyboardSwitchesToYesAndWraps) {
    ConfirmMenu menu;
    menu.open("confirm.main_menu_title", "");
    PauseMenuInput input;
    input.previousPressed = true;

    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), ConfirmMenu::YES_OPTION);

    input = PauseMenuInput{};
    input.confirmPressed = true;
    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::Yes);

    input = PauseMenuInput{};
    input.nextPressed = true;
    menu.handleInput(input);
    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), ConfirmMenu::YES_OPTION);
}

TEST(ConfirmMenuTest, MouseHoverSelectsAndClickActivates) {
    ConfirmMenu menu;
    menu.open("confirm.main_menu_title", "");
    PauseMenuInput input;
    input.hoveredOption = ConfirmMenu::YES_OPTION;
    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), ConfirmMenu::YES_OPTION);

    input = PauseMenuInput{};
    input.activatedOption = ConfirmMenu::NO_OPTION;
    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::No);

    input.activatedOption = ConfirmMenu::YES_OPTION;
    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::Yes);
}

TEST(ConfirmMenuTest, ReopeningResetsSelectionToNo) {
    ConfirmMenu menu;
    menu.open("confirm.main_menu_title", "");
    PauseMenuInput input;
    input.hoveredOption = ConfirmMenu::YES_OPTION;
    menu.handleInput(input);

    menu.open("confirm.save_and_quit_title", "");
    EXPECT_EQ(menu.getSelectedOptionIndex(), ConfirmMenu::NO_OPTION);
    EXPECT_EQ(menu.getTitleKey(), "confirm.save_and_quit_title");
    EXPECT_TRUE(menu.getMessageKey().empty());
}

TEST(ConfirmMenuTest, OutOfRangeClickIsIgnored) {
    ConfirmMenu menu;
    PauseMenuInput input;
    input.activatedOption = ConfirmMenu::OPTION_COUNT;
    EXPECT_EQ(menu.handleInput(input), ConfirmMenuAction::None);
}
