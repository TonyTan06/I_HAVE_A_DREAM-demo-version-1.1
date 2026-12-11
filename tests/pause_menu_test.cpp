#include "engine/pause_menu.h"

#include <gtest/gtest.h>

TEST(PauseMenuTest, OpensWithResumeSelected) {
    PauseMenu menu;

    menu.open();

    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}

TEST(PauseMenuTest, WrapsKeyboardSelectionInBothDirections) {
    PauseMenu menu;
    PauseMenuInput input;
    input.previousPressed = true;

    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), PauseMenu::OPTION_COUNT - 1);

    input.previousPressed = false;
    input.nextPressed = true;
    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}

TEST(PauseMenuTest, EachButtonReturnsItsAction) {
    PauseMenu menu;
    PauseMenuInput input;
    input.confirmPressed = true;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::Resume);

    input.confirmPressed = false;
    input.activatedOption = 1;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::OpenSettings);

    input.activatedOption = 2;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::Save);

    input.activatedOption = 3;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::ReturnToMainMenu);

    input.activatedOption = 4;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::SaveAndExit);
}

TEST(PauseMenuTest, OutOfRangeClickIsIgnored) {
    PauseMenu menu;
    PauseMenuInput input;
    input.activatedOption = PauseMenu::OPTION_COUNT;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::None);
}

TEST(PauseMenuTest, MouseHoverSelectsAndMouseClickActivatesAnOption) {
    PauseMenu menu;
    PauseMenuInput input;
    input.hoveredOption = 2;

    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 2);

    input = PauseMenuInput{};
    input.activatedOption = 2;
    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::Save);
}

TEST(PauseMenuTest, EscapeResumesTheGame) {
    PauseMenu menu;
    PauseMenuInput input;
    input.cancelPressed = true;

    EXPECT_EQ(menu.handleInput(input), PauseMenuAction::Resume);
}
