#include "localization/localization.h"

#include "raylib.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>
#include <system_error>

namespace {

using EntryTable = std::map<std::string, std::string>;

// 把嵌套对象展平成 "a.b.c" -> 文字；非字符串的值忽略。
void flattenInto(
    const nlohmann::json& node, const std::string& prefix, EntryTable& out) {
    for (auto item = node.begin(); item != node.end(); ++item) {
        const std::string key =
            prefix.empty() ? item.key() : prefix + "." + item.key();
        if (item->is_object()) {
            flattenInto(*item, key, out);
        } else if (item->is_string()) {
            out[key] = item->get<std::string>();
        }
    }
}

bool parseTable(const std::string& jsonText, EntryTable& out) {
    const nlohmann::json root =
        nlohmann::json::parse(jsonText, nullptr, false);
    if (root.is_discarded() || !root.is_object()) return false;

    EntryTable table;
    flattenInto(root, std::string(), table);
    out.swap(table);
    return true;
}

bool readFile(const std::filesystem::path& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    out = buffer.str();
    return true;
}

std::filesystem::path languageFile(
    const std::filesystem::path& directory, const std::string& code) {
    return directory / (code + ".json");
}

struct LanguageCodeLess {
    bool operator()(
        const LanguageInfo& left, const LanguageInfo& right) const {
        return left.code < right.code;
    }
};

} // namespace

Localization::Localization() = default;

bool Localization::loadLanguage(
    const std::filesystem::path& directory, const std::string& code) {
    std::string jsonText;
    if (code.empty() || !readFile(languageFile(directory, code), jsonText)) {
        return false;
    }
    if (!loadFromJsonText(jsonText, code)) return false;

    std::string fallbackText;
    if (code != FALLBACK_LANGUAGE &&
        readFile(languageFile(directory, FALLBACK_LANGUAGE), fallbackText)) {
        loadFallbackFromJsonText(fallbackText);
    } else {
        fallbackEntries_.clear();
    }
    return true;
}

bool Localization::loadFromJsonText(
    const std::string& jsonText, const std::string& code) {
    EntryTable table;
    if (!parseTable(jsonText, table)) return false;
    entries_.swap(table);
    languageCode_ = code;
    return true;
}

bool Localization::loadFallbackFromJsonText(const std::string& jsonText) {
    EntryTable table;
    if (!parseTable(jsonText, table)) return false;
    fallbackEntries_.swap(table);
    return true;
}

std::string Localization::text(const std::string& key) const {
    const auto found = entries_.find(key);
    if (found != entries_.end()) return found->second;
    const auto fallback = fallbackEntries_.find(key);
    if (fallback != fallbackEntries_.end()) return fallback->second;
    return key;
}

bool Localization::hasKey(const std::string& key) const {
    return entries_.count(key) > 0 || fallbackEntries_.count(key) > 0;
}

const std::string& Localization::getLanguageCode() const {
    return languageCode_;
}

std::size_t Localization::getEntryCount() const {
    return entries_.size();
}

std::vector<std::string> Localization::getKeys() const {
    std::vector<std::string> keys;
    keys.reserve(entries_.size());
    for (const auto& entry : entries_) keys.push_back(entry.first);
    return keys;
}

std::vector<int> Localization::collectCodepoints() const {
    std::set<int> codepoints;
    for (const EntryTable* table : {&entries_, &fallbackEntries_}) {
        for (const auto& entry : *table) {
            for (const int codepoint : decodeUtf8(entry.second)) {
                codepoints.insert(codepoint);
            }
        }
    }
    return std::vector<int>(codepoints.begin(), codepoints.end());
}

std::vector<LanguageInfo> Localization::listLanguages(
    const std::filesystem::path& directory) {
    std::vector<LanguageInfo> languages;
    std::error_code error;
    std::filesystem::directory_iterator iterator(directory, error);
    if (error) return languages;

    for (const std::filesystem::directory_entry& entry : iterator) {
        if (!entry.is_regular_file(error) ||
            entry.path().extension() != ".json") {
            continue;
        }
        std::string jsonText;
        EntryTable table;
        if (!readFile(entry.path(), jsonText) ||
            !parseTable(jsonText, table)) {
            continue;
        }
        LanguageInfo info;
        info.code = entry.path().stem().string();
        const auto name = table.find("language.name");
        info.name = name != table.end() ? name->second : info.code;
        languages.push_back(info);
    }
    std::sort(languages.begin(), languages.end(), LanguageCodeLess{});
    return languages;
}

std::string Localization::nextLanguageCode(
    const std::vector<LanguageInfo>& languages, const std::string& current) {
    if (languages.empty()) return current;
    for (std::size_t index = 0; index < languages.size(); ++index) {
        if (languages[index].code == current) {
            return languages[(index + 1) % languages.size()].code;
        }
    }
    return languages.front().code;
}

std::vector<int> Localization::collectCodepointsFromDirectory(
    const std::filesystem::path& directory) {
    std::set<int> codepoints;
    for (const LanguageInfo& language : listLanguages(directory)) {
        std::string jsonText;
        EntryTable table;
        if (!readFile(languageFile(directory, language.code), jsonText) ||
            !parseTable(jsonText, table)) {
            continue;
        }
        for (const auto& entry : table) {
            for (const int codepoint : decodeUtf8(entry.second)) {
                codepoints.insert(codepoint);
            }
        }
    }
    return std::vector<int>(codepoints.begin(), codepoints.end());
}

std::filesystem::path Localization::findLanguageDirectory() {
    std::error_code error;
    const std::filesystem::path local(LANGUAGE_DIRECTORY);
    if (std::filesystem::is_directory(local, error)) return local;

    const std::filesystem::path besideExecutable =
        std::filesystem::path(GetApplicationDirectory()) / LANGUAGE_DIRECTORY;
    if (std::filesystem::is_directory(besideExecutable, error)) {
        return besideExecutable;
    }
    return local;
}

std::vector<int> Localization::decodeUtf8(const std::string& text) {
    std::vector<int> codepoints;
    std::size_t index = 0;
    while (index < text.size()) {
        const unsigned char lead = static_cast<unsigned char>(text[index]);
        int length = 0;
        int codepoint = 0;
        if (lead < 0x80) {
            length = 1;
            codepoint = lead;
        } else if ((lead >> 5) == 0x6) {
            length = 2;
            codepoint = lead & 0x1F;
        } else if ((lead >> 4) == 0xE) {
            length = 3;
            codepoint = lead & 0x0F;
        } else if ((lead >> 3) == 0x1E) {
            length = 4;
            codepoint = lead & 0x07;
        }

        bool valid = length > 0 && index + length <= text.size();
        for (int offset = 1; valid && offset < length; ++offset) {
            const unsigned char next =
                static_cast<unsigned char>(text[index + offset]);
            if ((next >> 6) != 0x2) {
                valid = false;
            } else {
                codepoint = (codepoint << 6) | (next & 0x3F);
            }
        }

        if (valid) {
            codepoints.push_back(codepoint);
            index += static_cast<std::size_t>(length);
        } else {
            codepoints.push_back('?');
            ++index;
        }
    }
    return codepoints;
}
