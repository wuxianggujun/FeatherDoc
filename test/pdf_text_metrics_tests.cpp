#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "pdf_test_font_file.hpp"

#include <featherdoc/pdf/pdf_text_metrics.hpp>

#include <atomic>
#include <barrier>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

auto utf8_from_u8(std::u8string_view text) -> std::string {
    return {reinterpret_cast<const char *>(text.data()), text.size()};
}

[[nodiscard]] std::string environment_value(const char *name) {
#if defined(_WIN32)
    char *value = nullptr;
    std::size_t size = 0;
    if (::_dupenv_s(&value, &size, name) != 0 || value == nullptr) {
        return {};
    }

    std::string result(value, size > 0 ? size - 1 : 0);
    std::free(value);
    return result;
#else
    const char *value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
#endif
}

[[nodiscard]] std::vector<std::filesystem::path> candidate_proportional_fonts() {
    std::vector<std::filesystem::path> candidates;

    if (const auto configured =
            environment_value("FEATHERDOC_TEST_PROPORTIONAL_FONT");
        !configured.empty()) {
        candidates.emplace_back(configured);
    }

#if defined(_WIN32)
    candidates.emplace_back("C:/Windows/Fonts/arial.ttf");
    candidates.emplace_back("C:/Windows/Fonts/NotoSans-Regular.ttf");
    candidates.emplace_back("C:/Windows/Fonts/Deng.ttf");
#elif defined(__linux__)
    candidates.emplace_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
#endif

    return candidates;
}

[[nodiscard]] std::filesystem::path find_proportional_font() {
    for (const auto &candidate : candidate_proportional_fonts()) {
        if (std::filesystem::exists(candidate)) {
            return candidate;
        }
    }
    return {};
}

} // namespace

TEST_CASE("text metrics treat CJK text as wider than short latin text") {
    const auto latin_width =
        featherdoc::pdf::measure_text_width_points("AB", 12.0, "Helvetica");
    const auto cjk_width = featherdoc::pdf::measure_text_width_points(
        utf8_from_u8(u8"中文"), 12.0, "Helvetica");

    CHECK_GT(cjk_width, latin_width);
}

TEST_CASE("text metrics keep monospaced families consistent") {
    const auto first = featherdoc::pdf::measure_text_width_points(
        "iiii", 12.0, "Courier New");
    const auto second = featherdoc::pdf::measure_text_width_points(
        "WWWW", 12.0, "Courier New");

    CHECK(first == doctest::Approx(second));
}

TEST_CASE("text metrics estimate a usable line height") {
    const auto line_height =
        featherdoc::pdf::estimate_line_height_points(12.0, "Helvetica");

    CHECK_GT(line_height, 12.0);
}

TEST_CASE("text metrics use FreeType metrics when a font file is provided") {
    const auto font_path = find_proportional_font();
    if (font_path.empty()) {
        MESSAGE("skipping FreeType metrics test: set "
                "FEATHERDOC_TEST_PROPORTIONAL_FONT to run it");
        return;
    }

    const featherdoc::pdf::PdfTextMetricsOptions options{
        "Proportional Test Font",
        font_path,
    };

    const auto narrow =
        featherdoc::pdf::measure_text_width_points("iiii", 12.0, options);
    const auto wide =
        featherdoc::pdf::measure_text_width_points("WWWW", 12.0, options);

    CHECK_GT(wide, narrow);
    CHECK_GT(narrow, 1.0);
    CHECK_GT(wide, 12.0);

    const auto line_height =
        featherdoc::pdf::estimate_line_height_points(12.0, options);
    CHECK_GT(line_height, 0.0);
}

TEST_CASE("text metrics fall back when a font file cannot be loaded") {
    const featherdoc::pdf::PdfTextMetricsOptions options{
        "Courier New",
        "missing-font-file.ttf",
    };

    const auto first =
        featherdoc::pdf::measure_text_width_points("iiii", 12.0, options);
    const auto second =
        featherdoc::pdf::measure_text_width_points("WWWW", 12.0, options);

    CHECK(first == doctest::Approx(second));
}

TEST_CASE("FreeType measurements follow font installation, replacement and removal") {
    using namespace featherdoc::pdf;
    const auto source = find_proportional_font();
    if (source.empty()) {
        MESSAGE("set FEATHERDOC_TEST_PROPORTIONAL_FONT to test font updates");
        return;
    }
    const test::TemporaryFont font;
    const PdfTextMetricsOptions options{"Courier New", font.path};
    const auto spread = [&] {
        return measure_text_width_points("WWWW", 12.0, options) -
               measure_text_width_points("iiii", 12.0, options);
    };
    CHECK_EQ(spread(), 0.0);
    font.install(source);
    CHECK_GT(spread(), 0.0);
    const auto modified = std::filesystem::last_write_time(font.path);
    SUBCASE("same size, newer timestamp") {
        std::fstream stream(font.path, std::ios::binary | std::ios::in | std::ios::out);
        stream.write("invalid!", 8);
        stream.close();
        REQUIRE(stream.good());
        std::filesystem::last_write_time(font.path, modified + std::chrono::seconds(5));
    }
    SUBCASE("different size, same timestamp") {
        std::filesystem::resize_file(font.path, 8);
        std::filesystem::last_write_time(font.path, modified);
    }
    SUBCASE("deleted") {
        REQUIRE(std::filesystem::remove(font.path));
    }
    CHECK_EQ(spread(), 0.0);
    const auto restored_time = std::filesystem::exists(font.path)
        ? std::filesystem::last_write_time(font.path) : modified;
    font.install(source);
    std::filesystem::last_write_time(font.path, restored_time);
    CHECK_GT(spread(), 0.0);
}

TEST_CASE("parallel FreeType measurements after a font update match serial widths") {
    const auto font_path = find_proportional_font();
    if (font_path.empty()) {
        MESSAGE("skipping parallel measurements: set FEATHERDOC_TEST_PROPORTIONAL_FONT");
        return;
    }

    const featherdoc::pdf::PdfTextMetricsOptions reference{"Courier New", font_path};
    constexpr std::string_view samples[]{"iiii", "WWWW", "AVATAR", "m.\tW"};
    std::vector<double> expected;
    for (const auto sample : samples) {
        expected.push_back(
            featherdoc::pdf::measure_text_width_points(sample, 12.0, reference));
    }
    REQUIRE_GT(expected[1], expected[0]);

    const featherdoc::pdf::test::TemporaryFont font;
    const featherdoc::pdf::PdfTextMetricsOptions options{"Courier New", font.path};
    font.install(font_path);
    CHECK_EQ(featherdoc::pdf::measure_text_width_points(samples[0], 12.0, options),
             expected[0]);
    std::filesystem::resize_file(font.path, 8);
    CHECK_EQ(featherdoc::pdf::measure_text_width_points(samples[0], 12.0, options),
             featherdoc::pdf::measure_text_width_points(samples[1], 12.0, options));
    font.install(font_path);

    constexpr std::size_t worker_count = 4;
    std::barrier start(static_cast<std::ptrdiff_t>(worker_count));
    std::atomic<bool> mismatch{false};
    {
        std::vector<std::jthread> workers;
        workers.reserve(worker_count);
        for (std::size_t worker = 0; worker < worker_count; ++worker) {
            workers.emplace_back([&, worker] {
                start.arrive_and_wait();
                for (int iteration = 0; iteration < 300; ++iteration) {
                    if (featherdoc::pdf::measure_text_width_points(
                            samples[worker], 12.0, options) != expected[worker]) {
                        mismatch.store(true, std::memory_order_relaxed);
                        break;
                    }
                }
            });
        }
    }
    CHECK_FALSE(mismatch.load(std::memory_order_relaxed));
}
