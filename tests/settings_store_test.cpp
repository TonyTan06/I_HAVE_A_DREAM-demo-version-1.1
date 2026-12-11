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
