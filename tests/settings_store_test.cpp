#include "systems/settings_store.h"
#include "temporary_directory.h"

#include <gtest/gtest.h>

#include <fstream>

namespace {

GameSettings makeDefaults() {
    GameSettings defaults;
    defaults.language = "zh";
    return defaults;
}

} // namespace

TEST(SettingsStoreTest, MissingFileUsesDefaults) {
    TemporaryDirectory directory("i_have_a_dream_settings_test_");
    const GameSettings settings = SettingsStore::load(
        directory.path() / "settings.json", makeDefaults());
    EXPECT_EQ(settings.language, "zh");
    EXPECT_EQ(SettingsStore::load({}, makeDefaults()).language, "zh");
}

TEST(SettingsStoreTest, SavesAndLoadsLanguage) {
    TemporaryDirectory directory("i_have_a_dream_settings_test_");
    const std::filesystem::path path =
        directory.path() / "nested" / "settings.json";
    GameSettings settings;
    settings.language = "en";

    ASSERT_TRUE(SettingsStore::save(path, settings));
    EXPECT_EQ(SettingsStore::load(path, makeDefaults()).language, "en");
}

TEST(SettingsStoreTest, BrokenOrIncompleteFileUsesDefaults) {
    TemporaryDirectory directory("i_have_a_dream_settings_test_");
    const std::filesystem::path path = directory.path() / "settings.json";

    std::ofstream(path) << "{ not json";
    EXPECT_EQ(SettingsStore::load(path, makeDefaults()).language, "zh");

    std::ofstream(path, std::ios::trunc) << R"({"language": 3})";
    EXPECT_EQ(SettingsStore::load(path, makeDefaults()).language, "zh");

    std::ofstream(path, std::ios::trunc) << R"({"language": ""})";
    EXPECT_EQ(SettingsStore::load(path, makeDefaults()).language, "zh");
}

TEST(SettingsStoreTest, RejectsEmptyPathAndUsesSaveDirectory) {
    EXPECT_FALSE(SettingsStore::save({}, GameSettings{}));
    const std::filesystem::path path = SettingsStore::getDefaultSettingsPath();
    if (!path.empty()) {
        EXPECT_EQ(path.filename(), "settings.json");
    }
}

TEST(SettingsStoreTest, FullscreenDefaultsToWindowedAndRoundTrips) {
    TemporaryDirectory directory("i_have_a_dream_settings_test_");
    const std::filesystem::path path = directory.path() / "settings.json";
    EXPECT_FALSE(SettingsStore::load(path, makeDefaults()).fullscreen);

    GameSettings settings = makeDefaults();
    settings.fullscreen = true;
    ASSERT_TRUE(SettingsStore::save(path, settings));
    const GameSettings loaded = SettingsStore::load(path, makeDefaults());
    EXPECT_TRUE(loaded.fullscreen);
    EXPECT_EQ(loaded.language, "zh");
}

TEST(SettingsStoreTest, OldFileWithoutFullscreenKeepsOtherFields) {
    TemporaryDirectory directory("i_have_a_dream_settings_test_");
    const std::filesystem::path path = directory.path() / "settings.json";

    // 加入全屏之前保存的 settings.json 只有 language。
    std::ofstream(path) << R"({"language": "en"})";
    GameSettings loaded = SettingsStore::load(path, makeDefaults());
    EXPECT_EQ(loaded.language, "en");
    EXPECT_FALSE(loaded.fullscreen);

    // 类型错误的字段使用默认值，不影响其他字段。
    std::ofstream(path, std::ios::trunc)
        << R"({"language": "en", "fullscreen": "yes"})";
    loaded = SettingsStore::load(path, makeDefaults());
    EXPECT_EQ(loaded.language, "en");
    EXPECT_FALSE(loaded.fullscreen);
}
