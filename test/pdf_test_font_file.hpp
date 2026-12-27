#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace featherdoc::pdf::test {

class TemporaryFont final {
public:
    TemporaryFont() {
        if (!std::filesystem::create_directory(path.parent_path())) {
            throw std::runtime_error("cannot reserve temporary font directory");
        }
    }
    TemporaryFont(const TemporaryFont &) = delete;
    TemporaryFont &operator=(const TemporaryFont &) = delete;

    ~TemporaryFont() {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
        std::filesystem::remove(path.parent_path(), ignored);
    }

    void install(const std::filesystem::path &source) const {
        // Keep the fixture writable even when the system font is read-only.
        std::ifstream input(source, std::ios::binary);
        std::ofstream output(path, std::ios::binary);
        output << input.rdbuf();
        output.close();
        if (!input || !output || std::filesystem::file_size(path) !=
                                     std::filesystem::file_size(source)) {
            throw std::runtime_error("cannot copy test font");
        }
    }

    const std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("featherdoc-font-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count())) /
        "font.ttf";
};

} // namespace featherdoc::pdf::test
