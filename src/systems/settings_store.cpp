#include "systems/settings_store.h"

#include "systems/save_game_store.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <system_error>

namespace {

constexpr const char* SETTINGS_FILE_NAME = "settings.json";

// settings.json 里的字段名。
namespace SETTINGS_KEYS {
constexpr const char* LANGUAGE = "language";
constexpr const char* FULLSCREEN = "fullscreen";
} // namespace SETTINGS_KEYS

// 字段存在且是非空字符串时写入 value，否则保持原值。
void readNonEmptyString(
    const nlohmann::json& root, const char* key, std::string& value) {
    const auto field = root.find(key);
    if (field != root.end() && field->is_string() &&
        !field->get<std::string>().empty()) {
        value = field->get<std::string>();
    }
}

// 字段存在且是 true / false 时写入 value，否则保持原值。
void readBool(const nlohmann::json& root, const char* key, bool& value) {
    const auto field = root.find(key);
    if (field != root.end() && field->is_boolean()) {
        value = field->get<bool>();
    }
}

} // namespace

std::filesystem::path SettingsStore::getDefaultSettingsPath() {
    const std::filesystem::path savePath = SaveGameStore::getDefaultSavePath();
    if (savePath.empty()) return {};
    return savePath.parent_path() / SETTINGS_FILE_NAME;
}

GameSettings SettingsStore::load(
    const std::filesystem::path& path, const GameSettings& defaults) {
    GameSettings settings = defaults;
    if (path.empty()) return settings;

    std::ifstream file(path, std::ios::binary);
    if (!file) return settings;
    std::ostringstream buffer;
    buffer << file.rdbuf();

    const nlohmann::json root =
        nlohmann::json::parse(buffer.str(), nullptr, false);
    if (root.is_discarded() || !root.is_object()) return settings;

    // 每个字段单独读取：一个字段缺失或类型错误不影响其他字段。
    readNonEmptyString(root, SETTINGS_KEYS::LANGUAGE, settings.language);
    readBool(root, SETTINGS_KEYS::FULLSCREEN, settings.fullscreen);
    return settings;
}

bool SettingsStore::save(
    const std::filesystem::path& path, const GameSettings& settings) {
    if (path.empty() || path.filename().empty()) return false;

    std::error_code error;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) return false;
    }

    nlohmann::json root = nlohmann::json::object();
    root[SETTINGS_KEYS::LANGUAGE] = settings.language;
    root[SETTINGS_KEYS::FULLSCREEN] = settings.fullscreen;

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << root.dump(4) << '\n';
    return static_cast<bool>(file);
}
