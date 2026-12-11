#include "systems/settings_store.h"

#include "systems/save_game_store.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <system_error>

namespace {

constexpr const char* SETTINGS_FILE_NAME = "settings.json";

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

    const auto language = root.find("language");
    if (language != root.end() && language->is_string() &&
        !language->get<std::string>().empty()) {
        settings.language = language->get<std::string>();
    }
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
    root["language"] = settings.language;

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << root.dump(4) << '\n';
    return static_cast<bool>(file);
}
