#include "engine/defeat_menu.h"

#include <gtest/gtest.h>

TEST(DefeatMenuTest, OpensWithContinueSelected) {
    DefeatMenu menu;
    menu.open();
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}

TEST(DefeatMenuTest, ConfirmReturnsContinueOrSaveAndExit) {
    DefeatMenu menu;
    PauseMenuInput input;
    input.confirmPressed = true;
    EXPECT_EQ(menu.handleInput(input), DefeatMenuAction::Continue);

    input.confirmPressed = false;
    input.activatedOption = 1;
    EXPECT_EQ(menu.handleInput(input), DefeatMenuAction::SaveAndExit);
}

TEST(DefeatMenuTest, KeyboardSelectionWrapsAround) {
    DefeatMenu menu;
    PauseMenuInput input;
    input.previousPressed = true;
    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 1);

    input.previousPressed = false;
    input.nextPressed = true;
    menu.handleInput(input);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}

TEST(DefeatMenuTest, EscapeDoesNotCloseTheMenu) {
    DefeatMenu menu;
    PauseMenuInput input;
    input.cancelPressed = true;
    EXPECT_EQ(menu.handleInput(input), DefeatMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}

TEST(DefeatMenuTest, MouseHoverSelectsOption) {
    DefeatMenu menu;
    PauseMenuInput input;
    input.hoveredOption = 1;
    EXPECT_EQ(menu.handleInput(input), DefeatMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 1);
}
