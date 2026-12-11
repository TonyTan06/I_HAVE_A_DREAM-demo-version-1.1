#include "engine/settings_menu.h"

#include "raylib.h"

#include <string>

namespace {

constexpr float PANEL_WIDTH = 480.0F;
constexpr float PANEL_HEIGHT = 280.0F;
constexpr float BUTTON_WIDTH = 360.0F;
constexpr float BUTTON_HEIGHT = 48.0F;
constexpr float BUTTON_GAP = 12.0F;

Rectangle getPanelRectangle() {
    return Rectangle{
        (static_cast<float>(GetScreenWidth()) - PANEL_WIDTH) / 2.0F,
        (static_cast<float>(GetScreenHeight()) - PANEL_HEIGHT) / 2.0F,
        PANEL_WIDTH,
        PANEL_HEIGHT};
}

Rectangle getOptionRectangle(int optionIndex) {
    const Rectangle panel = getPanelRectangle();
    const float optionsHeight = SettingsMenu::OPTION_COUNT * BUTTON_HEIGHT +
        (SettingsMenu::OPTION_COUNT - 1) * BUTTON_GAP;
    const float firstOptionY =
        panel.y + (panel.height - optionsHeight) / 2.0F + 24.0F;
    return Rectangle{
        panel.x + (panel.width - BUTTON_WIDTH) / 2.0F,
        firstOptionY + optionIndex * (BUTTON_HEIGHT + BUTTON_GAP),
        BUTTON_WIDTH,
        BUTTON_HEIGHT};
}

int hitTestOption(float mouseX, float mouseY) {
    for (int optionIndex = 0; optionIndex < SettingsMenu::OPTION_COUNT;
         ++optionIndex) {
        if (CheckCollisionPointRec(
                Vector2{mouseX, mouseY}, getOptionRectangle(optionIndex))) {
            return optionIndex;
        }
    }
    return -1;
}

void drawCenteredText(const char* text, int y, int fontSize, Color color) {
    const int textWidth = MeasureText(text, fontSize);
    DrawText(text, (GetScreenWidth() - textWidth) / 2, y, fontSize, color);
}

} // namespace

SettingsMenu::SettingsMenu()
    : selectedOptionIndex_(0),
      previousMouseX_(0.0F),
      previousMouseY_(0.0F),
      hasPreviousMousePosition_(false) {
}

void SettingsMenu::open() {
    selectedOptionIndex_ = 0;
    hasPreviousMousePosition_ = false;
}

SettingsMenuAction SettingsMenu::updateFromDevices(float deltaTime) {
    const Vector2 mousePosition = GetMousePosition();
    const bool mouseMoved = !hasPreviousMousePosition_ ||
        mousePosition.x != previousMouseX_ ||
        mousePosition.y != previousMouseY_;

    PauseMenuInput input;
    input.cancelPressed = IsKeyPressed(KEY_ESCAPE);
    input.previousPressed = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    input.nextPressed = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    input.confirmPressed =
        IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
    if (mouseMoved) {
        input.hoveredOption = hitTestOption(mousePosition.x, mousePosition.y);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        input.activatedOption =
            hitTestOption(mousePosition.x, mousePosition.y);
    }

    previousMouseX_ = mousePosition.x;
    previousMouseY_ = mousePosition.y;
    hasPreviousMousePosition_ = true;
    return handleInput(input, deltaTime);
}

SettingsMenuAction SettingsMenu::handleInput(
    const PauseMenuInput& input, float deltaTime) {
    (void)deltaTime;
    if (input.cancelPressed) return SettingsMenuAction::Back;

    if (input.hoveredOption >= 0 && input.hoveredOption < OPTION_COUNT) {
        selectedOptionIndex_ = input.hoveredOption;
    }
    if (input.previousPressed) {
        selectedOptionIndex_ =
            (selectedOptionIndex_ + OPTION_COUNT - 1) % OPTION_COUNT;
    }
    if (input.nextPressed) {
        selectedOptionIndex_ = (selectedOptionIndex_ + 1) % OPTION_COUNT;
    }

    if (input.activatedOption >= 0 && input.activatedOption < OPTION_COUNT) {
        selectedOptionIndex_ = input.activatedOption;
        return activateSelectedOption();
    }
    if (input.confirmPressed) return activateSelectedOption();
    return SettingsMenuAction::None;
}

void SettingsMenu::draw(bool isFullscreen) const {
    DrawRectangle(
        0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 165});

    const Rectangle panel = getPanelRectangle();
    DrawRectangleRounded(panel, 0.08F, 8, Color{28, 34, 46, 245});
    DrawRectangleRoundedLinesEx(
        panel, 0.08F, 8, 2.0F, Color{116, 198, 255, 255});
    drawCenteredText(
        "SETTINGS", static_cast<int>(panel.y + 24.0F), 32, RAYWHITE);

    for (int optionIndex = 0; optionIndex < OPTION_COUNT; ++optionIndex) {
        const bool selected = optionIndex == selectedOptionIndex_;
        const Rectangle optionRectangle = getOptionRectangle(optionIndex);
        DrawRectangleRounded(
            optionRectangle, 0.14F, 6,
            selected ? Color{43, 111, 154, 255} : Color{48, 57, 72, 255});
        DrawRectangleRoundedLinesEx(
            optionRectangle, 0.14F, 6, selected ? 2.0F : 1.0F,
            selected ? SKYBLUE : Color{86, 96, 112, 255});

        const std::string label = optionIndex == 0
            ? std::string("FULLSCREEN: ") + (isFullscreen ? "ON" : "OFF")
            : std::string("BACK");
        const int labelWidth = MeasureText(label.c_str(), 22);
        DrawText(
            label.c_str(),
            static_cast<int>(
                optionRectangle.x + (optionRectangle.width - labelWidth) / 2.0F),
            static_cast<int>(optionRectangle.y + 13.0F),
            22,
            selected ? WHITE : LIGHTGRAY);
    }

    // 盖住下层页面的操作提示，避免两行提示叠在一起。
    DrawRectangle(
        0, GetScreenHeight() - 36, GetScreenWidth(), 36, Color{14, 16, 22, 255});
    drawCenteredText(
        "W/S or arrows: navigate    Enter / mouse: select    Esc: back",
        GetScreenHeight() - 30, 16, LIGHTGRAY);
}

int SettingsMenu::getSelectedOptionIndex() const {
    return selectedOptionIndex_;
}

SettingsMenuAction SettingsMenu::activateSelectedOption() const {
    return selectedOptionIndex_ == 0
        ? SettingsMenuAction::ToggleFullscreen
        : SettingsMenuAction::Back;
}
