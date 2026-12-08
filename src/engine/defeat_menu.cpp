#include "engine/defeat_menu.h"

#include "raylib.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace {

constexpr float PANEL_WIDTH = 480.0F;
constexpr float PANEL_HEIGHT = 260.0F;
constexpr float BUTTON_WIDTH = 360.0F;
constexpr float BUTTON_HEIGHT = 48.0F;
constexpr float BUTTON_GAP = 12.0F;
constexpr float FEEDBACK_LIFETIME = 2.5F;

const std::array<const char*, DefeatMenu::OPTION_COUNT> OPTION_LABELS{
    "CONTINUE",
    "SAVE & QUIT"};

Rectangle getPanelRectangle() {
    return Rectangle{
        (static_cast<float>(GetScreenWidth()) - PANEL_WIDTH) / 2.0F,
        (static_cast<float>(GetScreenHeight()) - PANEL_HEIGHT) / 2.0F,
        PANEL_WIDTH,
        PANEL_HEIGHT};
}

Rectangle getOptionRectangle(int optionIndex) {
    const Rectangle panel = getPanelRectangle();
    const float optionsHeight = DefeatMenu::OPTION_COUNT * BUTTON_HEIGHT +
        (DefeatMenu::OPTION_COUNT - 1) * BUTTON_GAP;
    const float firstOptionY =
        panel.y + (panel.height - optionsHeight) / 2.0F + 24.0F;
    return Rectangle{
        panel.x + (panel.width - BUTTON_WIDTH) / 2.0F,
        firstOptionY + optionIndex * (BUTTON_HEIGHT + BUTTON_GAP),
        BUTTON_WIDTH,
        BUTTON_HEIGHT};
}

int hitTestOption(float mouseX, float mouseY) {
    for (int optionIndex = 0; optionIndex < DefeatMenu::OPTION_COUNT;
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

DefeatMenu::DefeatMenu()
    : selectedOptionIndex_(0),
      feedbackRemainingTime_(0.0F),
      previousMouseX_(0.0F),
      previousMouseY_(0.0F),
      hasPreviousMousePosition_(false) {
}

void DefeatMenu::open() {
    selectedOptionIndex_ = 0;
    feedbackMessage_.clear();
    feedbackRemainingTime_ = 0.0F;
    hasPreviousMousePosition_ = false;
}

DefeatMenuAction DefeatMenu::updateFromDevices(float deltaTime) {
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

DefeatMenuAction DefeatMenu::handleInput(
    const PauseMenuInput& input, float deltaTime) {
    feedbackRemainingTime_ =
        std::max(0.0F, feedbackRemainingTime_ - deltaTime);

    // 死亡页面必须做出选择，Esc 不会关闭它。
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
    if (input.confirmPressed) {
        return activateSelectedOption();
    }
    return DefeatMenuAction::None;
}

void DefeatMenu::draw() const {
    DrawRectangle(
        0, 0, GetScreenWidth(), GetScreenHeight(), Color{40, 0, 0, 165});

    const Rectangle panel = getPanelRectangle();
    DrawRectangleRounded(panel, 0.08F, 8, Color{38, 24, 28, 245});
    DrawRectangleRoundedLinesEx(
        panel, 0.08F, 8, 2.0F, Color{230, 80, 80, 255});
    drawCenteredText(
        "YOU DIED", static_cast<int>(panel.y + 24.0F), 32, RAYWHITE);

    for (int optionIndex = 0; optionIndex < OPTION_COUNT; ++optionIndex) {
        const bool selected = optionIndex == selectedOptionIndex_;
        const Rectangle optionRectangle = getOptionRectangle(optionIndex);
        DrawRectangleRounded(
            optionRectangle, 0.14F, 6,
            selected ? Color{150, 52, 52, 255} : Color{60, 46, 50, 255});
        DrawRectangleRoundedLinesEx(
            optionRectangle, 0.14F, 6, selected ? 2.0F : 1.0F,
            selected ? Color{255, 150, 150, 255} : Color{110, 90, 96, 255});

        const char* label =
            OPTION_LABELS[static_cast<std::size_t>(optionIndex)];
        const int labelWidth = MeasureText(label, 22);
        DrawText(
            label,
            static_cast<int>(
                optionRectangle.x + (optionRectangle.width - labelWidth) / 2.0F),
            static_cast<int>(optionRectangle.y + 13.0F),
            22,
            selected ? WHITE : LIGHTGRAY);
    }

    if (feedbackRemainingTime_ > 0.0F && !feedbackMessage_.empty()) {
        drawCenteredText(
            feedbackMessage_.c_str(),
            static_cast<int>(panel.y + panel.height - 30.0F),
            18,
            ORANGE);
    }

    drawCenteredText(
        "W/S or arrows: navigate    Enter: select",
        GetScreenHeight() - 30,
        16,
        LIGHTGRAY);
}

void DefeatMenu::showSaveFailed() {
    feedbackMessage_ = "SAVE FAILED - GAME NOT CLOSED";
    feedbackRemainingTime_ = FEEDBACK_LIFETIME;
}

int DefeatMenu::getSelectedOptionIndex() const {
    return selectedOptionIndex_;
}

DefeatMenuAction DefeatMenu::activateSelectedOption() const {
    return selectedOptionIndex_ == 0
        ? DefeatMenuAction::Continue
        : DefeatMenuAction::SaveAndExit;
}
