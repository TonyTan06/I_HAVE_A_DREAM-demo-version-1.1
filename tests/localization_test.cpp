#include "localization/localization.h"
#include "temporary_directory.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

namespace {

void writeFile(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    file << text;
}

const char* const ENGLISH_JSON = R"({
    "language": {"name": "English"},
    "menu": {"start": "START", "quit": "QUIT"}
})";

const char* const CHINESE_JSON = R"({
    "language": {"name": "中文"},
    "menu": {"start": "开始"}
})";

} // namespace

TEST(LocalizationTest, FlattensNestedKeys) {
    Localization localization;
    ASSERT_TRUE(localization.loadFromJsonText(ENGLISH_JSON, "en"));

    EXPECT_EQ(localization.getLanguageCode(), "en");
    EXPECT_EQ(localization.text("menu.start"), "START");
    EXPECT_EQ(localization.text("language.name"), "English");
    EXPECT_EQ(localization.getEntryCount(), 3U);
}

TEST(LocalizationTest, MissingKeyFallsBackToEnglishThenToKey) {
    Localization localization;
    ASSERT_TRUE(localization.loadFromJsonText(CHINESE_JSON, "zh"));
    ASSERT_TRUE(localization.loadFallbackFromJsonText(ENGLISH_JSON));

    EXPECT_EQ(localization.text("menu.start"), "开始");
    EXPECT_EQ(localization.text("menu.quit"), "QUIT");
    EXPECT_EQ(localization.text("menu.missing"), "menu.missing");
    EXPECT_TRUE(localization.hasKey("menu.quit"));
    EXPECT_FALSE(localization.hasKey("menu.missing"));
}

TEST(LocalizationTest, InvalidJsonKeepsPreviousLanguage) {
    Localization localization;
    ASSERT_TRUE(localization.loadFromJsonText(ENGLISH_JSON, "en"));

    EXPECT_FALSE(localization.loadFromJsonText("{ broken", "xx"));
    EXPECT_FALSE(localization.loadFromJsonText("[1, 2]", "xx"));
    EXPECT_EQ(localization.getLanguageCode(), "en");
    EXPECT_EQ(localization.text("menu.start"), "START");
}

TEST(LocalizationTest, NonStringValuesAreIgnored) {
    Localization localization;
    ASSERT_TRUE(localization.loadFromJsonText(
        R"({"a": 1, "b": true, "c": "text", "d": ["x"]})", "en"));
    EXPECT_EQ(localization.getEntryCount(), 1U);
    EXPECT_EQ(localization.text("a"), "a");
}

TEST(LocalizationTest, LoadsLanguageFilesFromDirectory) {
    TemporaryDirectory directory("i_have_a_dream_lang_test_");
    writeFile(directory.path() / "en.json", ENGLISH_JSON);
    writeFile(directory.path() / "zh.json", CHINESE_JSON);
    writeFile(directory.path() / "broken.json", "{");
    writeFile(directory.path() / "notes.txt", "not a language");

    Localization localization;
    ASSERT_TRUE(localization.loadLanguage(directory.path(), "zh"));
    EXPECT_EQ(localization.text("menu.start"), "开始");
    EXPECT_EQ(localization.text("menu.quit"), "QUIT"); // 英文后备
    EXPECT_FALSE(localization.loadLanguage(directory.path(), "fr"));
    EXPECT_EQ(localization.getLanguageCode(), "zh");

    const std::vector<LanguageInfo> languages =
        Localization::listLanguages(directory.path());
    ASSERT_EQ(languages.size(), 2U);
    EXPECT_EQ(languages[0].code, "en");
    EXPECT_EQ(languages[0].name, "English");
    EXPECT_EQ(languages[1].code, "zh");
    EXPECT_EQ(languages[1].name, "中文");
}

TEST(LocalizationTest, NextLanguageCodeCyclesThroughList) {
    const std::vector<LanguageInfo> languages{
        {"en", "English"}, {"zh", "中文"}};
    EXPECT_EQ(Localization::nextLanguageCode(languages, "en"), "zh");
    EXPECT_EQ(Localization::nextLanguageCode(languages, "zh"), "en");
    EXPECT_EQ(Localization::nextLanguageCode(languages, "fr"), "en");
    EXPECT_EQ(Localization::nextLanguageCode({}, "zh"), "zh");
}

TEST(LocalizationTest, DecodesUtf8AndReplacesInvalidBytes) {
    EXPECT_EQ(Localization::decodeUtf8("A中"),
              (std::vector<int>{'A', 0x4E2D}));
    EXPECT_EQ(Localization::decodeUtf8(std::string("\xFF") + "B"),
              (std::vector<int>{'?', 'B'}));
    EXPECT_EQ(Localization::decodeUtf8("\xE4\xB8"),
              (std::vector<int>{'?', '?'}));
}

TEST(LocalizationTest, CollectsCodepointsOfAllLanguages) {
    TemporaryDirectory directory("i_have_a_dream_lang_test_");
    writeFile(directory.path() / "en.json", ENGLISH_JSON);
    writeFile(directory.path() / "zh.json", CHINESE_JSON);

    const std::vector<int> codepoints =
        Localization::collectCodepointsFromDirectory(directory.path());
    EXPECT_TRUE(std::is_sorted(codepoints.begin(), codepoints.end()));
    for (const int expected : {static_cast<int>('S'), 0x5F00, 0x6587}) {
        EXPECT_NE(std::find(codepoints.begin(), codepoints.end(), expected),
                  codepoints.end());
    }
}

// 检查项目里真实的 lang/*.json：每种语言的 key 必须和英文完全一样，
// 这样加了新文字却漏翻译（或多写了 key）时测试会失败。
TEST(LocalizationTest, ProjectLanguageFilesHaveSameKeysAsEnglish) {
    const std::filesystem::path directory(I_HAVE_A_DREAM_LANG_DIR);
    const std::vector<LanguageInfo> languages =
        Localization::listLanguages(directory);
    ASSERT_GE(languages.size(), 2U);

    Localization english;
    ASSERT_TRUE(english.loadLanguage(directory, "en"));
    for (const char* key :
         {"game.title", "common.settings", "settings.language",
          "pause.main_menu", "defeat.title", "hud.controls"}) {
        EXPECT_TRUE(english.hasKey(key)) << "en.json is missing " << key;
    }

    for (const LanguageInfo& language : languages) {
        Localization localization;
        ASSERT_TRUE(localization.loadLanguage(directory, language.code));
        EXPECT_EQ(localization.getKeys(), english.getKeys())
            << language.code << ".json keys differ from en.json";
    }
}
