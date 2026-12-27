#include <featherdoc/pdf/pdf_text_shaper.hpp>

#include "pdf_file_io.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <memory>
#include <string>

#if defined(FEATHERDOC_ENABLE_PDF_TEXT_SHAPER)
#include <hb-ot.h>
#include <hb.h>
#endif

namespace featherdoc::pdf {
namespace {

#if defined(FEATHERDOC_ENABLE_PDF_TEXT_SHAPER)
struct HbBlobCloser {
    void operator()(hb_blob_t *blob) const noexcept {
        hb_blob_destroy(blob);
    }
};

struct HbBufferCloser {
    void operator()(hb_buffer_t *buffer) const noexcept {
        hb_buffer_destroy(buffer);
    }
};

struct HbFaceCloser {
    void operator()(hb_face_t *face) const noexcept {
        hb_face_destroy(face);
    }
};

struct HbFontCloser {
    void operator()(hb_font_t *font) const noexcept {
        hb_font_destroy(font);
    }
};

template <typename T, typename Closer> using HbPtr = std::unique_ptr<T, Closer>;

using FontBytes = std::shared_ptr<const detail::binary_file_buffer>;

struct FontBytesEntry {
    std::filesystem::path path;
    std::filesystem::file_time_type modified;
    std::uintmax_t size{};
    FontBytes bytes;
};

thread_local std::array<FontBytesEntry, 4> font_bytes_cache;

void discard_font_bytes(const FontBytes &bytes) {
    for (auto &entry : font_bytes_cache) {
        if (entry.bytes == bytes) {
            entry = {};
            break;
        }
    }
}

[[nodiscard]] FontBytes load_font_bytes(const std::filesystem::path &path) {
    // Keep repeated measurements local to each thread and bound cache memory.
    constexpr std::uintmax_t max_cached_font_size = 16U * 1024U * 1024U;
    auto &cache = font_bytes_cache;
    std::error_code error;
    const auto key = std::filesystem::absolute(path, error).lexically_normal();
    if (error) {
        return std::make_shared<const detail::binary_file_buffer>(
            detail::read_binary_file(path));
    }
    const auto size = std::filesystem::file_size(key, error);
    const auto modified = error ? std::filesystem::file_time_type{}
                                : std::filesystem::last_write_time(key, error);
    const auto found = std::find_if(cache.begin(), cache.end(),
                                    [&](const FontBytesEntry &entry) {
        return entry.bytes && entry.path == key;
    });
    if (found != cache.end()) {
        if (!error && found->modified == modified && found->size == size) {
            std::rotate(cache.begin(), found, found + 1);
            return cache.front().bytes;
        }
        // Never resurrect a prior version when a path is reused.
        *found = {};
        std::rotate(found, found + 1, cache.end());
    }
    const auto bytes = std::make_shared<const detail::binary_file_buffer>(
        detail::read_binary_file(key));
    if (!error && size <= max_cached_font_size && !bytes->empty() &&
        bytes->size() == size &&
        std::filesystem::last_write_time(key, error) == modified && !error) {
        std::move_backward(cache.begin(), cache.end() - 1, cache.end());
        cache.front() = FontBytesEntry{key, modified, size, bytes};
    }
    return bytes;
}

[[nodiscard]] double hb_position_to_points(hb_position_t value,
                                           double scale) noexcept {
    return static_cast<double>(value) * scale;
}

[[nodiscard]] PdfGlyphDirection
pdf_glyph_direction_from_harfbuzz(hb_direction_t direction) noexcept {
    switch (direction) {
    case HB_DIRECTION_LTR:
        return PdfGlyphDirection::left_to_right;
    case HB_DIRECTION_RTL:
        return PdfGlyphDirection::right_to_left;
    case HB_DIRECTION_TTB:
        return PdfGlyphDirection::top_to_bottom;
    case HB_DIRECTION_BTT:
        return PdfGlyphDirection::bottom_to_top;
    default:
        return PdfGlyphDirection::unknown;
    }
}

[[nodiscard]] hb_direction_t
pdf_glyph_direction_to_harfbuzz(PdfGlyphDirection direction) noexcept {
    switch (direction) {
    case PdfGlyphDirection::left_to_right:
        return HB_DIRECTION_LTR;
    case PdfGlyphDirection::right_to_left:
        return HB_DIRECTION_RTL;
    case PdfGlyphDirection::top_to_bottom:
        return HB_DIRECTION_TTB;
    case PdfGlyphDirection::bottom_to_top:
        return HB_DIRECTION_BTT;
    case PdfGlyphDirection::unknown:
        return HB_DIRECTION_INVALID;
    }

    return HB_DIRECTION_INVALID;
}

[[nodiscard]] std::string harfbuzz_tag_to_string(hb_tag_t tag) {
    char tag_chars[4]{};
    hb_tag_to_string(tag, tag_chars);

    std::string result{tag_chars, tag_chars + 4};
    while (!result.empty() && result.back() == ' ') {
        result.pop_back();
    }
    return result;
}

[[nodiscard]] std::string
pdf_glyph_script_tag_from_harfbuzz(hb_script_t script) {
    if (script == HB_SCRIPT_INVALID) {
        return {};
    }
    return harfbuzz_tag_to_string(hb_script_to_iso15924_tag(script));
}

[[nodiscard]] hb_script_t
harfbuzz_script_from_pdf_tag(std::string_view script_tag) noexcept {
    if (script_tag.empty() || script_tag.size() > 4U) {
        return HB_SCRIPT_INVALID;
    }
    return hb_script_from_iso15924_tag(
        hb_tag_from_string(script_tag.data(),
                           static_cast<int>(script_tag.size())));
}

[[nodiscard]] std::string
pdf_glyph_language_tag_from_harfbuzz(hb_language_t language) {
    if (language == HB_LANGUAGE_INVALID) {
        return {};
    }
    const char *language_text = hb_language_to_string(language);
    return language_text == nullptr ? std::string{} : std::string{language_text};
}
#endif

[[nodiscard]] PdfGlyphRun make_base_run(std::string_view text,
                                        const PdfTextShaperOptions &options) {
    PdfGlyphRun run;
    run.text.assign(text.begin(), text.end());
    run.font_file_path = options.font_file_path;
    run.font_size_points = options.font_size_points;
    return run;
}

} // namespace

bool pdf_text_shaper_has_harfbuzz() noexcept {
#if defined(FEATHERDOC_ENABLE_PDF_TEXT_SHAPER)
    return true;
#else
    return false;
#endif
}

PdfGlyphRun shape_pdf_text(std::string_view text,
                           const PdfTextShaperOptions &options) {
    auto run = make_base_run(text, options);
    if (text.empty()) {
        return run;
    }
    if (options.font_size_points <= 0.0) {
        run.error_message = "Font size must be positive";
        return run;
    }
    if (options.font_file_path.empty()) {
        run.error_message = "Font path is empty";
        return run;
    }
    std::error_code path_error;
#if !defined(FEATHERDOC_ENABLE_PDF_TEXT_SHAPER)
    if (!std::filesystem::exists(options.font_file_path, path_error)) {
        run.error_message = "Font path does not exist: " +
                            detail::path_for_diagnostic(options.font_file_path);
    } else {
        run.error_message = "PDF text shaping is not enabled";
    }
    return run;
#else
    if (text.size() >
        static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        run.error_message = "Text is too large for HarfBuzz shaping";
        return run;
    }
    const auto font_data = load_font_bytes(options.font_file_path);
    HbPtr<hb_blob_t, HbBlobCloser> source_blob(
        font_data->empty() ||
                font_data->size() >
                    static_cast<std::size_t>(
                        std::numeric_limits<unsigned int>::max())
            ? nullptr
            : hb_blob_create(
                  reinterpret_cast<const char *>(font_data->data()),
                  static_cast<unsigned int>(font_data->size()),
                  // font_data outlives the blob, face, and font.
                  HB_MEMORY_MODE_READONLY, nullptr, nullptr));
    if (!source_blob) {
        discard_font_bytes(font_data);
        const bool missing = !std::filesystem::exists(options.font_file_path, path_error)
                             && !path_error;
        run.error_message = (missing ? "Font path does not exist: "
                                     : "Unable to load font for shaping: ") +
                            detail::path_for_diagnostic(options.font_file_path);
        return run;
    }

    HbPtr<hb_face_t, HbFaceCloser> face(
        hb_face_create_or_fail(source_blob.get(), 0));
    if (!face) {
        discard_font_bytes(font_data);
        run.error_message = "Unable to create HarfBuzz face: " +
                            detail::path_for_diagnostic(options.font_file_path);
        return run;
    }

    const auto units_per_em = hb_face_get_upem(face.get());
    if (units_per_em == 0U) {
        discard_font_bytes(font_data);
        run.error_message = "HarfBuzz face has zero units per em: " +
                            detail::path_for_diagnostic(options.font_file_path);
        return run;
    }

    HbPtr<hb_font_t, HbFontCloser> font(hb_font_create(face.get()));
    if (!font) {
        run.error_message = "Unable to create HarfBuzz font: " +
                            detail::path_for_diagnostic(options.font_file_path);
        return run;
    }

    const auto signed_upem = static_cast<int>(std::min<std::uint32_t>(
        units_per_em, static_cast<std::uint32_t>(std::numeric_limits<int>::max())));
    hb_font_set_scale(font.get(), signed_upem, signed_upem);
    hb_ot_font_set_funcs(font.get());

    HbPtr<hb_buffer_t, HbBufferCloser> buffer(hb_buffer_create());
    if (!buffer) {
        run.error_message = "Unable to create HarfBuzz buffer";
        return run;
    }

    const auto text_size = static_cast<int>(text.size());
    hb_buffer_add_utf8(buffer.get(), text.data(), text_size, 0, text_size);
    if (options.direction != PdfGlyphDirection::unknown) {
        hb_buffer_set_direction(
            buffer.get(), pdf_glyph_direction_to_harfbuzz(options.direction));
    }
    if (!options.script_tag.empty()) {
        const auto script = harfbuzz_script_from_pdf_tag(options.script_tag);
        if (script == HB_SCRIPT_INVALID) {
            run.error_message =
                "Script tag must be a valid ISO 15924 tag: " +
                options.script_tag;
            return run;
        }
        hb_buffer_set_script(buffer.get(), script);
    }
    if (!options.language_tag.empty()) {
        const auto language = hb_language_from_string(
            options.language_tag.c_str(),
            static_cast<int>(options.language_tag.size()));
        if (language == HB_LANGUAGE_INVALID) {
            run.error_message = "Language tag is invalid: " +
                                options.language_tag;
            return run;
        }
        hb_buffer_set_language(buffer.get(), language);
    }
    hb_buffer_guess_segment_properties(buffer.get());
    run.direction =
        pdf_glyph_direction_from_harfbuzz(hb_buffer_get_direction(buffer.get()));
    run.script_tag =
        pdf_glyph_script_tag_from_harfbuzz(hb_buffer_get_script(buffer.get()));
    run.language_tag =
        pdf_glyph_language_tag_from_harfbuzz(
            hb_buffer_get_language(buffer.get()));
    hb_shape(font.get(), buffer.get(), nullptr, 0U);

    unsigned int glyph_count = 0U;
    const hb_glyph_info_t *glyph_infos =
        hb_buffer_get_glyph_infos(buffer.get(), &glyph_count);
    const hb_glyph_position_t *glyph_positions =
        hb_buffer_get_glyph_positions(buffer.get(), &glyph_count);
    if (glyph_infos == nullptr || glyph_positions == nullptr ||
        glyph_count == 0U) {
        run.error_message = "HarfBuzz produced no glyphs";
        return run;
    }

    const double scale =
        options.font_size_points / static_cast<double>(signed_upem);
    run.glyphs.reserve(glyph_count);
    for (unsigned int index = 0U; index < glyph_count; ++index) {
        run.glyphs.push_back(PdfGlyphPosition{
            glyph_infos[index].codepoint,
            glyph_infos[index].cluster,
            hb_position_to_points(glyph_positions[index].x_advance, scale),
            hb_position_to_points(glyph_positions[index].y_advance, scale),
            hb_position_to_points(glyph_positions[index].x_offset, scale),
            hb_position_to_points(glyph_positions[index].y_offset, scale),
        });
    }

    run.used_harfbuzz = true;
    return run;
#endif
}

} // namespace featherdoc::pdf
