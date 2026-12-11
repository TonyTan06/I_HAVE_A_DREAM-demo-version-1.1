#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

// 一个语言文件的基本信息：code 是文件名（lang/zh.json -> "zh"），
// name 是文件里 "language.name" 的值，用来在设置页显示。
struct LanguageInfo {
    std::string code;
    std::string name;
};

// 语言表：UI 代码只写 key（例如 "pause.resume"），由这里换成当前语言的文字。
// 语言文件是 lang/<code>.json，可以按页面分组嵌套，读取时会展平成
// "分组.子key" 的形式。查找顺序：当前语言 -> 后备语言（英文） -> key 本身，
// 所以漏翻译的地方会直接显示 key，一眼就能看出来。
class Localization {
public:
    static constexpr const char* FALLBACK_LANGUAGE = "en";
    static constexpr const char* LANGUAGE_DIRECTORY = "lang";

    Localization();

    // 读取 <directory>/<code>.json 作为当前语言，并读取英文作为后备。
    // 当前语言文件不存在或格式错误时返回 false，原来的语言保持不变。
    bool loadLanguage(
        const std::filesystem::path& directory, const std::string& code);
    // 直接从 JSON 文本读取（测试用，也方便以后从别处加载）。
    bool loadFromJsonText(
        const std::string& jsonText, const std::string& code);
    bool loadFallbackFromJsonText(const std::string& jsonText);

    // 找不到 key 时返回 key 本身。
    std::string text(const std::string& key) const;
    bool hasKey(const std::string& key) const;
    const std::string& getLanguageCode() const;
    std::size_t getEntryCount() const;
    // 当前语言文件自己的全部 key（不含后备语言），已排序。
    std::vector<std::string> getKeys() const;

    // 当前语言和后备语言里用到的所有字符（Unicode 码点，已去重排序），
    // 字体按这个列表生成字形。
    std::vector<int> collectCodepoints() const;

    // 列出目录里所有 *.json 语言文件，按 code 排序；格式错误的文件跳过。
    static std::vector<LanguageInfo> listLanguages(
        const std::filesystem::path& directory);
    // 设置页"语言"按钮：返回列表里 current 的下一种语言（到末尾回到第一个）。
    // current 不在列表里时返回第一个；列表为空时返回 current。
    static std::string nextLanguageCode(
        const std::vector<LanguageInfo>& languages,
        const std::string& current);
    // 目录里所有语言文件用到的字符合集；字体一次生成全部语言的字形，
    // 切换语言时不用重新加载字体。
    static std::vector<int> collectCodepointsFromDirectory(
        const std::filesystem::path& directory);
    // 找 lang 目录：先看工作目录，再看可执行文件旁边（需要 raylib 初始化前也能用）。
    static std::filesystem::path findLanguageDirectory();
    // 把 UTF-8 文本拆成码点；非法字节按 '?' 处理。
    static std::vector<int> decodeUtf8(const std::string& text);

private:
    std::map<std::string, std::string> entries_;
    std::map<std::string, std::string> fallbackEntries_;
    std::string languageCode_;
};
