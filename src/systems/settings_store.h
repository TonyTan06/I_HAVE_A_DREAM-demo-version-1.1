#pragma once

#include <filesystem>
#include <string>

// 玩家可以在设置页修改、需要在下次启动时保留的选项。
// 以后加音量、按键等设置时：
//   1. 在这里加字段（带默认值）；
//   2. 在 settings_store.cpp 的 SETTINGS_KEYS 加 JSON key，并在 load() / save() 各加一行；
//   3. 在 settings_store_test.cpp 加读写测试。
// 旧的 settings.json 缺少新字段时会自动使用默认值，不需要迁移。
struct GameSettings {
    std::string language;
    bool fullscreen = false;
};

// 读写 settings.json。和存档放在同一个用户数据目录：
// macOS ~/Library/Application Support/I_HAVE_A_DREAM/settings.json，
// Windows %APPDATA%\I_HAVE_A_DREAM\settings.json，Linux ~/.local/share/I_HAVE_A_DREAM/settings.json。
class SettingsStore final {
public:
    static std::filesystem::path getDefaultSettingsPath();

    // 文件不存在、格式错误或缺少字段时，对应字段保留 defaults 里的值。
    static GameSettings load(
        const std::filesystem::path& path, const GameSettings& defaults);
    static bool save(
        const std::filesystem::path& path, const GameSettings& settings);
};
