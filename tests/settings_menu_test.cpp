#include "engine/settings_menu.h"

#include <gtest/gtest.h>

TEST(SettingsMenuTest, HasFullscreenLanguageAndBack) {
    SettingsMenu menu;
    menu.open();
    EXPECT_EQ(SettingsMenu::OPTION_COUNT, 3);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);

    PauseMenuInput input;
    input.activatedOption = 0;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::ToggleFullscreen);

    input.activatedOption = 1;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::NextLanguage);

    input.activatedOption = 2;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::Back);
}

TEST(SettingsMenuTest, EscapeGoesBack) {
    SettingsMenu menu;
    PauseMenuInput input;
    input.cancelPressed = true;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::Back);
}

TEST(SettingsMenuTest, KeyboardSelectionWrapsAndConfirmActivates) {
    SettingsMenu menu;
    PauseMenuInput input;
    input.previousPressed = true;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::None);
    EXPECT_EQ(menu.getSelectedOptionIndex(), 2);

    input = PauseMenuInput{};
    input.confirmPressed = true;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::Back);
}

TEST(SettingsMenuTest, OutOfRangeClickIsIgnoredAndOpenResetsSelection) {
    SettingsMenu menu;
    PauseMenuInput input;
    input.activatedOption = 3;
    EXPECT_EQ(menu.handleInput(input), SettingsMenuAction::None);

    input = PauseMenuInput{};
    input.hoveredOption = 1;
    menu.handleInput(input);
    menu.open();
    EXPECT_EQ(menu.getSelectedOptionIndex(), 0);
}
