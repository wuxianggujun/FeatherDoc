#pragma once

#include <featherdoc/detail/path.hpp>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <utility>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace featherdoc::pdf::detail {

// Own only the files we successfully reserved. The PDF writer keeps the
// file open. Image extraction requires a closed path until layout handoff.
class TemporaryFile final {
public:
    TemporaryFile() = default;
    TemporaryFile(const TemporaryFile &) = delete;
    TemporaryFile &operator=(const TemporaryFile &) = delete;

    ~TemporaryFile() {
        if (stream_) {
            std::fclose(stream_);
        }
        if (owned_) {
            std::error_code ignored;
            std::filesystem::remove(path_, ignored);
        }
    }

    [[nodiscard]] bool reserve(const std::filesystem::path &directory,
                               const std::string &suffix,
                               const std::filesystem::path &avoid = {}) {
        static std::atomic<std::uint64_t> sequence{0U};
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int attempt = 0; attempt < 64; ++attempt) {
            const auto id = sequence.fetch_add(1U, std::memory_order_relaxed);
            path_ = directory / (".featherdoc-pdf-" + std::to_string(stamp) +
                                 "-" + std::to_string(id) + suffix);
            if (path_ == avoid) {
                continue;
            }
#ifdef _WIN32
            const int error = _wfopen_s(&stream_, path_.c_str(), L"wbx");
#else
            stream_ = std::fopen(path_.c_str(), "wbx");
            const int error = errno;
#endif
            if (stream_) {
                owned_ = true;
                return true;
            }
            if (error != EEXIST) {
                break;
            }
        }
        return false;
    }

    [[nodiscard]] bool close() {
        const bool flushed = std::fflush(stream_) == 0 && std::ferror(stream_) == 0;
        return std::fclose(std::exchange(stream_, nullptr)) == 0 && flushed;
    }
    [[nodiscard]] std::FILE *stream() const { return stream_; }
    [[nodiscard]] const std::filesystem::path &path() const { return path_; }
    void release() noexcept { owned_ = false; }

private:
    std::filesystem::path path_;
    std::FILE *stream_{nullptr};
    bool owned_{false};
};

using binary_file_buffer = std::vector<unsigned char>;

[[nodiscard]] inline auto
read_binary_file(const std::filesystem::path &path) -> binary_file_buffer {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) {
        return {};
    }

    const auto size = static_cast<std::streamoff>(input.tellg());
    binary_file_buffer bytes;
    if (size <= 0 || size > std::numeric_limits<std::streamsize>::max() ||
        static_cast<std::uintmax_t>(size) > bytes.max_size()) {
        return {};
    }

    bytes.resize(static_cast<std::size_t>(size));
    if (!input.seekg(0) ||
        !input.read(reinterpret_cast<char *>(bytes.data()),
                    static_cast<std::streamsize>(size))) {
        return {};
    }
    return bytes;
}

[[nodiscard]] inline auto
path_for_diagnostic(const std::filesystem::path &path) -> std::string {
    return featherdoc::detail::path_to_utf8(path);
}

} // namespace featherdoc::pdf::detail
