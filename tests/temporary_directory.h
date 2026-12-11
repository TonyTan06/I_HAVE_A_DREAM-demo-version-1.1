#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>

// 测试用的临时目录，析构时整个删除。
class TemporaryDirectory final {
public:
    explicit TemporaryDirectory(const std::string& prefix) {
        static std::atomic<unsigned long long> sequence{0};
        const auto timestamp =
            std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
            (prefix + std::to_string(timestamp) + "_" +
             std::to_string(sequence.fetch_add(1)));
        std::filesystem::create_directories(path_);
    }

    ~TemporaryDirectory() {
        std::error_code removeError;
        std::filesystem::remove_all(path_, removeError);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const std::filesystem::path& path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};
