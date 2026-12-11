#pragma once

#include <filesystem>
#include <string>

// 玩家可以在设置页修改、需要在下次启动时保留的选项。
// 以后加音量、按键等设置时往这里加字段，并在 settings_store.cpp 里读写。
struct GameSettings {
    std::string language;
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
