#include "rendering/ui_text.h"

#include "localization/localization.h"

#include <algorithm>
#include <cmath>
#include <string>

UiText::UiText(const Localization& localization)
    : localization_(localization), font_{}, fontLoaded_(false) {
}

UiText::~UiText() {
    // 字体纹理必须在 CloseWindow 前由 unloadFont() 释放；这里不调用 raylib。
}

bool UiText::loadFont(const std::vector<int>& codepoints) {
    unloadFont();

    std::string path = FONT_PATH;
    if (!FileExists(path.c_str())) {
        path = std::string(GetApplicationDirectory()) + FONT_PATH;
    }
    if (!FileExists(path.c_str())) {
        TraceLog(LOG_WARNING, "UI font not found: %s", FONT_PATH);
        return false;
    }

    std::vector<int> glyphs = withAsciiCodepoints(codepoints);
    font_ = LoadFontEx(
        path.c_str(), FONT_LOAD_SIZE, glyphs.data(),
        static_cast<int>(glyphs.size()));
    fontLoaded_ = font_.texture.id != 0 && font_.glyphCount > 0;
    if (!fontLoaded_) {
        font_ = Font{};
        return false;
    }
    // 像素字体放大时不能做线性插值，否则会糊。
    SetTextureFilter(font_.texture, TEXTURE_FILTER_POINT);
    return true;
}

void UiText::unloadFont() {
    if (!fontLoaded_) return;
    UnloadFont(font_);
    font_ = Font{};
    fontLoaded_ = false;
}

bool UiText::hasFont() const {
    return fontLoaded_;
}

std::string UiText::text(const std::string& key) const {
    return localization_.text(key);
}

int UiText::measure(const std::string& text, int fontSize) const {
    if (!fontLoaded_) return MeasureText(text.c_str(), fontSize);
    const float size = static_cast<float>(snapFontSize(fontSize));
    return static_cast<int>(
        MeasureTextEx(font_, text.c_str(), size, 0.0F).x);
}

void UiText::draw(
    const std::string& text, int x, int y, int fontSize, Color color) const {
    if (!fontLoaded_) {
        DrawText(text.c_str(), x, y, fontSize, color);
        return;
    }
    DrawTextEx(
        font_, text.c_str(),
        Vector2{static_cast<float>(x), static_cast<float>(y)},
        static_cast<float>(snapFontSize(fontSize)), 0.0F, color);
}

void UiText::drawCentered(
    const std::string& text, int y, int fontSize, Color color) const {
    draw(text, (GetScreenWidth() - measure(text, fontSize)) / 2, y,
         fontSize, color);
}

void UiText::drawInRectangle(
    const std::string& text, Rectangle rectangle, int fontSize,
    Color color) const {
    const int height = fontLoaded_ ? snapFontSize(fontSize) : fontSize;
    draw(text,
         static_cast<int>(
             rectangle.x + (rectangle.width - measure(text, fontSize)) / 2.0F),
         static_cast<int>(rectangle.y + (rectangle.height - height) / 2.0F),
         fontSize, color);
}

int UiText::snapFontSize(int requestedSize) {
    const int multiple = static_cast<int>(std::lround(
        static_cast<double>(requestedSize) / BASE_FONT_SIZE));
    return std::max(1, multiple) * FONT_LOAD_SIZE;
}

std::vector<int> UiText::withAsciiCodepoints(std::vector<int> codepoints) {
    for (int codepoint = 32; codepoint <= 126; ++codepoint) {
        codepoints.push_back(codepoint);
    }
    std::sort(codepoints.begin(), codepoints.end());
    codepoints.erase(
        std::unique(codepoints.begin(), codepoints.end()), codepoints.end());
    return codepoints;
}
