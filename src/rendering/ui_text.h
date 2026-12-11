#pragma once

#include "raylib.h"

#include <string>
#include <vector>

class Localization;

// 所有 UI 文字都经过这里：按 key 取当前语言的文字，并用像素字体绘制。
// 字体没加载时（例如单元测试没有窗口，或字体文件缺失）退回 raylib 默认字体，
// 默认字体只有英文字形，中文会显示成问号。
class UiText {
public:
    // 字体的设计尺寸：每个字的像素格是 12×12。像素字体只有在整数倍放大时才清晰。
    static constexpr int BASE_FONT_SIZE = 12;
    // raylib 的字号是"行高"（ascent - descent），不是字的大小。
    // 这款字体 unitsPerEm = 1200、ascent = 1300、descent = -300，行高是字大小的 16/12 倍，
    // 所以要按 16 加载，字形才正好落在 12 像素的格子上；按 12 加载会被缩成 9 像素而发糊。
    // 换字体时要按新字体的 (ascent - descent) / unitsPerEm 重新算。
    static constexpr int FONT_LOAD_SIZE = 16;
    static constexpr const char* FONT_PATH =
        "assets/fonts/fusion-pixel-12px-proportional-zh_hans.ttf";

    explicit UiText(const Localization& localization);
    ~UiText();

    UiText(const UiText&) = delete;
    UiText& operator=(const UiText&) = delete;

    // 需要窗口。只生成 codepoints 里的字形（再加上全部 ASCII 可见字符）。
    bool loadFont(const std::vector<int>& codepoints);
    // 必须在 CloseWindow 之前调用。
    void unloadFont();
    bool hasFont() const;

    // 当前语言里 key 对应的文字；找不到时返回 key。
    std::string text(const std::string& key) const;

    int measure(const std::string& text, int fontSize) const;
    void draw(
        const std::string& text, int x, int y, int fontSize,
        Color color) const;
    // 在屏幕水平居中绘制。
    void drawCentered(
        const std::string& text, int y, int fontSize, Color color) const;
    // 在矩形内水平居中、垂直居中绘制（按钮文字用）。
    void drawInRectangle(
        const std::string& text, Rectangle rectangle, int fontSize,
        Color color) const;

    // 把请求的字号（大约等于字的像素高）换成整数倍放大：
    // 倍数 = round(请求 / 12)，最小 1 倍；返回给 raylib 的字号 = 倍数 × FONT_LOAD_SIZE。
    // 例如请求 22 → 2 倍 → 字高 24 像素（raylib 字号 32）。
    static int snapFontSize(int requestedSize);
    // codepoints 加上 ASCII 32~126，去重排序。
    static std::vector<int> withAsciiCodepoints(std::vector<int> codepoints);

private:
    const Localization& localization_;
    Font font_;
    bool fontLoaded_;
};
