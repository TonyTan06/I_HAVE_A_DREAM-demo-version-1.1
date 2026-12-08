#include "engine/main_menu.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

namespace {

constexpr float BUTTON_WIDTH = 320.0F;
constexpr float BUTTON_HEIGHT = 48.0F;
constexpr float BUTTON_GAP = 12.0F;
constexpr float FIRST_BUTTON_Y = 140.0F;
constexpr float FEEDBACK_LIFETIME = 2.0F;

// 项目目前没有中文字库，按钮文字先用英文，避免显示成方框。
const std::array<const char*, MainMenu::MAIN_OPTION_COUNT> MAIN_OPTION_LABELS{
    "SELECT LEVEL",
    "TRAINING",
    "OPTIONS",
    "QUIT GAME"};

Rectangle getOptionRectangle(int optionIndex) {
    return Rectangle{
        (static_cast<float>(GetScreenWidth()) - BUTTON_WIDTH) / 2.0F,
        FIRST_BUTTON_Y + optionIndex * (BUTTON_HEIGHT + BUTTON_GAP),
        BUTTON_WIDTH,
        BUTTON_HEIGHT};
}

int hitTestOption(int optionCount, float mouseX, float mouseY) {
    for (int optionIndex = 0; optionIndex < optionCount; ++optionIndex) {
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

MainMenu::MainMenu()
    : page_(MainMenuPage::Main),
      selectedOptionIndex_(0),
      feedbackRemainingTime_(0.0F),
      previousMouseX_(0.0F),
      previousMouseY_(0.0F),
      hasPreviousMousePosition_(false),
      background_{},
      backgroundLoaded_(false) {
}

MainMenu::~MainMenu() {
    // 纹理必须在 CloseWindow 前由 unloadAssets() 释放；这里不调用 raylib。
}

void MainMenu::loadAssets() {
    if (backgroundLoaded_) return;

    std::string path = BACKGROUND_IMAGE_PATH;
    if (!FileExists(path.c_str())) {
        path = std::string(GetApplicationDirectory()) + BACKGROUND_IMAGE_PATH;
    }
    if (!FileExists(path.c_str())) return; // 没有背景图：使用占位背景

    background_ = LoadTexture(path.c_str());
    backgroundLoaded_ = background_.id != 0;
}

void MainMenu::unloadAssets() {
    if (!backgroundLoaded_) return;

    UnloadTexture(background_);
    background_ = Texture2D{};
    backgroundLoaded_ = false;
}

void MainMenu::open() {
    page_ = MainMenuPage::Main;
    selectedOptionIndex_ = 0;
    feedbackMessage_.clear();
    feedbackRemainingTime_ = 0.0F;
    hasPreviousMousePosition_ = false;
}

MainMenuAction MainMenu::updateFromDevices(float deltaTime) {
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
        input.hoveredOption = hitTestOption(
            getOptionCount(), mousePosition.x, mousePosition.y);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        input.activatedOption = hitTestOption(
            getOptionCount(), mousePosition.x, mousePosition.y);
    }

    previousMouseX_ = mousePosition.x;
    previousMouseY_ = mousePosition.y;
    hasPreviousMousePosition_ = true;
    return handleInput(input, deltaTime);
}

MainMenuAction MainMenu::handleInput(
    const PauseMenuInput& input, float deltaTime) {
    feedbackRemainingTime_ =
        std::max(0.0F, feedbackRemainingTime_ - deltaTime);

    if (input.cancelPressed) {
        // 选项页按 Esc 回到主页面；主页面按 Esc 不做任何事。
        if (page_ == MainMenuPage::Options) {
            page_ = MainMenuPage::Main;
            selectedOptionIndex_ = 2;
        }
        return MainMenuAction::None;
    }

    const int optionCount = getOptionCount();
    if (input.hoveredOption >= 0 && input.hoveredOption < optionCount) {
        selectedOptionIndex_ = input.hoveredOption;
    }
    if (input.previousPressed) {
        selectedOptionIndex_ =
            (selectedOptionIndex_ + optionCount - 1) % optionCount;
    }
    if (input.nextPressed) {
        selectedOptionIndex_ = (selectedOptionIndex_ + 1) % optionCount;
    }

    if (input.activatedOption >= 0 && input.activatedOption < optionCount) {
        selectedOptionIndex_ = input.activatedOption;
        return activateSelectedOption();
    }
    if (input.confirmPressed) {
        return activateSelectedOption();
    }
    return MainMenuAction::None;
}

void MainMenu::draw(bool isFullscreen) const {
    drawBackground();

    drawCenteredText("I Have A Dream", 48, 48, RAYWHITE);
    if (page_ == MainMenuPage::Options) {
        drawCenteredText("OPTIONS", 104, 22, LIGHTGRAY);
    }

    for (int optionIndex = 0; optionIndex < getOptionCount(); ++optionIndex) {
        const bool selected = optionIndex == selectedOptionIndex_;
        const Rectangle optionRectangle = getOptionRectangle(optionIndex);
        // 按钮占位：纯色圆角矩形，以后可以换成按钮贴图。
        DrawRectangleRounded(
            optionRectangle, 0.14F, 6,
            selected ? Color{43, 111, 154, 255} : Color{48, 57, 72, 230});
        DrawRectangleRoundedLinesEx(
            optionRectangle, 0.14F, 6, selected ? 2.0F : 1.0F,
            selected ? SKYBLUE : Color{86, 96, 112, 255});

        std::string label;
        if (page_ == MainMenuPage::Main) {
            label = MAIN_OPTION_LABELS[static_cast<std::size_t>(optionIndex)];
        } else if (optionIndex == 0) {
            label = std::string("FULLSCREEN: ") + (isFullscreen ? "ON" : "OFF");
        } else {
            label = "BACK";
        }
        const int labelWidth = MeasureText(label.c_str(), 22);
        DrawText(
            label.c_str(),
            static_cast<int>(
                optionRectangle.x + (optionRectangle.width - labelWidth) / 2.0F),
            static_cast<int>(optionRectangle.y + 13.0F),
            22,
            selected ? WHITE : LIGHTGRAY);
    }

    if (feedbackRemainingTime_ > 0.0F && !feedbackMessage_.empty()) {
        drawCenteredText(
            feedbackMessage_.c_str(), GetScreenHeight() - 56, 18, ORANGE);
    }
    drawCenteredText(
        "W/S or arrows: navigate    Enter / mouse: select    Esc: back",
        GetScreenHeight() - 30, 16, LIGHTGRAY);
}

MainMenuPage MainMenu::getPage() const {
    return page_;
}

int MainMenu::getSelectedOptionIndex() const {
    return selectedOptionIndex_;
}

bool MainMenu::hasBackgroundImage() const {
    return backgroundLoaded_;
}

int MainMenu::getOptionCount() const {
    return page_ == MainMenuPage::Main
        ? MAIN_OPTION_COUNT
        : OPTIONS_OPTION_COUNT;
}

std::string MainMenu::getVisibleFeedback() const {
    if (feedbackRemainingTime_ <= 0.0F) return std::string();
    return feedbackMessage_;
}

MainMenuAction MainMenu::activateSelectedOption() {
    if (page_ == MainMenuPage::Options) {
        if (selectedOptionIndex_ == 0) return MainMenuAction::ToggleFullscreen;

        page_ = MainMenuPage::Main;
        selectedOptionIndex_ = 2;
        return MainMenuAction::None;
    }

    switch (selectedOptionIndex_) {
        case 0:
            // 关卡选择还没有内容，先给一个提示，证明按钮能点。
            feedbackMessage_ = "LEVEL SELECT - COMING SOON";
            feedbackRemainingTime_ = FEEDBACK_LIFETIME;
            return MainMenuAction::SelectLevel;
        case 1:
            return MainMenuAction::StartTraining;
        case 2:
            page_ = MainMenuPage::Options;
            selectedOptionIndex_ = 0;
            return MainMenuAction::None;
        case 3:
            return MainMenuAction::Quit;
        default:
            return MainMenuAction::None;
    }
}

void MainMenu::drawBackground() const {
    if (backgroundLoaded_) {
        DrawTexturePro(
            background_,
            Rectangle{0.0F, 0.0F,
                      static_cast<float>(background_.width),
                      static_cast<float>(background_.height)},
            Rectangle{0.0F, 0.0F,
                      static_cast<float>(GetScreenWidth()),
                      static_cast<float>(GetScreenHeight())},
            Vector2{0.0F, 0.0F}, 0.0F, WHITE);
        return;
    }

    // 背景占位：上下渐变，左上角标注占位图的路径。
    DrawRectangleGradientV(
        0, 0, GetScreenWidth(), GetScreenHeight(),
        Color{20, 24, 40, 255}, Color{60, 30, 50, 255});
    DrawText(
        TextFormat("BACKGROUND PLACEHOLDER (%s)", BACKGROUND_IMAGE_PATH),
        12, 12, 14, Color{150, 150, 170, 255});
}
