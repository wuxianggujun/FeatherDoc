#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <list>
#include <optional>
#include <utility>

namespace featherdoc::pdf::detail {

// The caller must hold its mutex through the last use of the returned face.
template <typename Face> class FreeTypeCache {
    struct Stamp {
        std::uintmax_t size;
        std::filesystem::file_time_type modified;
        bool operator==(const Stamp &) const = default;
    };

    struct Entry {
        std::filesystem::path path;
        Stamp stamp;
        Face face;
    };

    static std::optional<Stamp> stamp(const std::filesystem::path &path) {
        std::error_code error;
        const auto size = std::filesystem::file_size(path, error);
        if (error || size == 0) {
            return std::nullopt;
        }
        const auto modified = std::filesystem::last_write_time(path, error);
        if (error) {
            return std::nullopt;
        }
        return Stamp{size, modified};
    }

    static constexpr std::size_t capacity = 16;
    std::list<Entry> entries_;

public:
    template <typename Loader>
    [[nodiscard]] const Face *get(const std::filesystem::path &path,
                                  Loader load) noexcept try {
        if (path.empty()) {
            return nullptr;
        }
        std::error_code error;
        auto key = std::filesystem::absolute(path, error).lexically_normal();
        if (error) {
            return nullptr;
        }
        const auto current = stamp(key);
        const auto found = std::find_if(entries_.begin(), entries_.end(),
            [&](const Entry &entry) { return entry.path == key; });
        if (found != entries_.end()) {
            if (current == found->stamp) {
                entries_.splice(entries_.begin(), entries_, found);
                return &entries_.front().face;
            }
            // Destroy FT_Face before its backing bytes and library.
            entries_.erase(found);
        }
        if (!current) {
            return nullptr;
        }
        auto face = load(key);
        if (!face || stamp(key) != current) {
            return nullptr;
        }
        entries_.push_front(Entry{std::move(key), *current, std::move(*face)});
        if (entries_.size() > capacity) {
            entries_.pop_back();
        }
        return &entries_.front().face;
    } catch (const std::exception &) {
        // The noexcept measurement API can still use its fallback metrics.
        return nullptr;
    }
};

} // namespace featherdoc::pdf::detail
