#include "engine/confirm_menu.h"

#include "raylib.h"

#include <array>
#include <cstddef>

namespace {

constexpr float PANEL_WIDTH = 520.0F;
constexpr float PANEL_HEIGHT = 220.0F;
constexpr float BUTTON_WIDTH = 180.0F;
constexpr float BUTTON_HEIGHT = 48.0F;
constexpr float BUTTON_GAP = 32.0F;
constexpr float BUTTON_BOTTOM_MARGIN = 28.0F;
constexpr int HINT_BAR_HEIGHT = 40;

// 按钮文字的语言 key，实际文字在 lang/*.json。顺序与 YES_OPTION / NO_OPTION 一致。
const std::array<const char*, ConfirmMenu::OPTION_COUNT> OPTION_KEYS{
    "confirm.yes",
    "confirm.no"};

Rectangle getPanelRectangle() {
    return Rectangle{
        (static_cast<float>(GetScreenWidth()) - PANEL_WIDTH) / 2.0F,
        (static_cast<float>(GetScreenHeight()) - PANEL_HEIGHT) / 2.0F,
        PANEL_WIDTH,
        PANEL_HEIGHT};
}

// "是"和"否"左右并排。
Rectangle getOptionRectangle(int optionIndex) {
    const Rectangle panel = getPanelRectangle();
    const float optionsWidth = ConfirmMenu::OPTION_COUNT * BUTTON_WIDTH +
        (ConfirmMenu::OPTION_COUNT - 1) * BUTTON_GAP;
    const float firstOptionX = panel.x + (panel.width - optionsWidth) / 2.0F;
    return Rectangle{
        firstOptionX + optionIndex * (BUTTON_WIDTH + BUTTON_GAP),
        panel.y + panel.height - BUTTON_HEIGHT - BUTTON_BOTTOM_MARGIN,
        BUTTON_WIDTH,
        BUTTON_HEIGHT};
}

int hitTestOption(float mouseX, float mouseY) {
    for (int optionIndex = 0; optionIndex < ConfirmMenu::OPTION_COUNT;
         ++optionIndex) {
        if (CheckCollisionPointRec(
                Vector2{mouseX, mouseY}, getOptionRectangle(optionIndex))) {
            return optionIndex;
        }
    }
    return -1;
}

} // namespace

ConfirmMenu::ConfirmMenu()
    : selectedOptionIndex_(NO_OPTION),
      previousMouseX_(0.0F),
      previousMouseY_(0.0F),
      hasPreviousMousePosition_(false) {
}

void ConfirmMenu::open(
    const std::string& titleKey, const std::string& messageKey) {
    titleKey_ = titleKey;
    messageKey_ = messageKey;
    selectedOptionIndex_ = NO_OPTION;
    hasPreviousMousePosition_ = false;
}

ConfirmMenuAction ConfirmMenu::updateFromDevices(float deltaTime) {
    const Vector2 mousePosition = GetMousePosition();
    const bool mouseMoved = !hasPreviousMousePosition_ ||
        mousePosition.x != previousMouseX_ ||
        mousePosition.y != previousMouseY_;

    // 按钮左右排列，所以左右键也能切换；上下键和 W/S 保持与其他页面一致。
    PauseMenuInput input;
    input.cancelPressed = IsKeyPressed(KEY_ESCAPE);
    input.previousPressed = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) ||
        IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    input.nextPressed = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) ||
        IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    input.confirmPressed =
        IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
    // 刚打开的那一帧不跟随鼠标悬停，否则鼠标正好停在"是"上时默认选中会被改掉。
    if (mouseMoved && hasPreviousMousePosition_) {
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

ConfirmMenuAction ConfirmMenu::handleInput(
    const PauseMenuInput& input, float deltaTime) {
    (void)deltaTime;

    if (input.cancelPressed) return ConfirmMenuAction::No;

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
    return ConfirmMenuAction::None;
}

void ConfirmMenu::draw(const UiText& text) const {
    DrawRectangle(
        0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 120});

    const Rectangle panel = getPanelRectangle();
    DrawRectangleRounded(panel, 0.08F, 8, Color{28, 34, 46, 250});
    DrawRectangleRoundedLinesEx(
        panel, 0.08F, 8, 2.0F, Color{255, 196, 92, 255});

    text.drawCentered(
        text.text(titleKey_), static_cast<int>(panel.y + 28.0F), 24,
        RAYWHITE);
    if (!messageKey_.empty()) {
        text.drawCentered(
            text.text(messageKey_), static_cast<int>(panel.y + 76.0F), 12,
            LIGHTGRAY);
    }

    for (int optionIndex = 0; optionIndex < OPTION_COUNT; ++optionIndex) {
        const bool selected = optionIndex == selectedOptionIndex_;
        const Rectangle optionRectangle = getOptionRectangle(optionIndex);
        DrawRectangleRounded(
            optionRectangle, 0.14F, 6,
            selected ? Color{43, 111, 154, 255} : Color{48, 57, 72, 255});
        DrawRectangleRoundedLinesEx(
            optionRectangle, 0.14F, 6, selected ? 2.0F : 1.0F,
            selected ? SKYBLUE : Color{86, 96, 112, 255});

        text.drawInRectangle(
            text.text(OPTION_KEYS[static_cast<std::size_t>(optionIndex)]),
            optionRectangle, 24, selected ? WHITE : LIGHTGRAY);
    }

    // 下层页面的底部提示在同一位置，先盖住它再写确认页自己的提示。
    DrawRectangle(
        0, GetScreenHeight() - HINT_BAR_HEIGHT, GetScreenWidth(),
        HINT_BAR_HEIGHT, Color{12, 14, 20, 255});
    text.drawCentered(
        text.text("confirm.hint"), GetScreenHeight() - 30, 12, LIGHTGRAY);
}

int ConfirmMenu::getSelectedOptionIndex() const {
    return selectedOptionIndex_;
}

const std::string& ConfirmMenu::getTitleKey() const {
    return titleKey_;
}

const std::string& ConfirmMenu::getMessageKey() const {
    return messageKey_;
}

ConfirmMenuAction ConfirmMenu::activateSelectedOption() const {
    return selectedOptionIndex_ == YES_OPTION
        ? ConfirmMenuAction::Yes
        : ConfirmMenuAction::No;
}
