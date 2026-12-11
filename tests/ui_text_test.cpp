#include "localization/localization.h"
#include "rendering/ui_text.h"

#include <gtest/gtest.h>

#include <vector>

// 返回值是 raylib 字号（行高），等于整数倍数 × 16；字本身高 倍数 × 12 像素。
TEST(UiTextTest, SnapsFontSizeToWholePixelScale) {
    EXPECT_EQ(UiText::snapFontSize(1), 16);
    EXPECT_EQ(UiText::snapFontSize(16), 16);
    EXPECT_EQ(UiText::snapFontSize(18), 32);
    EXPECT_EQ(UiText::snapFontSize(22), 32);
    EXPECT_EQ(UiText::snapFontSize(32), 48);
    EXPECT_EQ(UiText::snapFontSize(48), 64);
}

TEST(UiTextTest, AddsAsciiAndRemovesDuplicateCodepoints) {
    const std::vector<int> codepoints =
        UiText::withAsciiCodepoints({0x4E2D, 'A', 0x4E2D});
    EXPECT_EQ(codepoints.size(), 95U + 1U);
    EXPECT_EQ(codepoints.front(), ' ');
    EXPECT_EQ(codepoints.back(), 0x4E2D);
}

TEST(UiTextTest, LooksUpTextWithoutWindowOrFont) {
    Localization localization;
    ASSERT_TRUE(localization.loadFromJsonText(
        R"({"pause": {"title": "暂停"}})", "zh"));
    UiText text(localization);

    EXPECT_FALSE(text.hasFont());
    EXPECT_EQ(text.text("pause.title"), "暂停");
    EXPECT_EQ(text.text("pause.unknown"), "pause.unknown");
    text.unloadFont(); // 没加载字体时调用也安全
}
