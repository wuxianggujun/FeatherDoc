#include <featherdoc/pdf/pdf_parser.hpp>

#include <featherdoc/detail/path.hpp>

#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

extern "C" {
#include <fpdf_edit.h>
#include <fpdf_text.h>
#include <fpdfview.h>
}

namespace featherdoc::pdf {
namespace {

#include "pdfium_parser_text_objects.inc"
#include "pdfium_parser_text_structure.inc"
#include "pdfium_parser_table_candidates.inc"
#include "pdfium_parser_page_structure.inc"

// PDFium can expose a supplementary character as two consecutive UTF-16
// units. Emit a single Unicode scalar and keep the geometry of both units.
void append_page_characters(FPDF_TEXTPAGE page, int count,
                            const PdfParseOptions &options, PdfParsedPage &out) {
    out.text_spans.reserve(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        auto code = static_cast<std::uint32_t>(FPDFText_GetUnicode(page, index));
        if (code == 0U) {
            continue;
        }
        const int first = index;
        if (code >= 0xD800U && code <= 0xDBFFU && index + 1 < count) {
            const auto low = FPDFText_GetUnicode(page, index + 1);
            if (is_surrogate_pair(code, low)) {
                code = decode_surrogate_pair(code, low);
                ++index;
            }
        }
        auto &span = out.text_spans.emplace_back();
        append_utf8(span.text, code);
        span.font_size_points = FPDFText_GetFontSize(page, first);
        if (options.extract_geometry) {
            for (int i = first; i <= index; ++i) {
                if (const auto box = character_bounds(page, i)) {
                    expand_rect(span.bounds, *box);
                }
            }
        }
    }
}

}  // namespace

PdfParseResult PdfiumParser::parse(const std::filesystem::path &input_path,
                                   const PdfParseOptions &options) {
    PdfParseResult result;

    if (input_path.empty() || featherdoc::detail::path_has_embedded_nul(input_path)) {
        result.error_message = "PDF input path is empty or contains an embedded NUL";
        return result;
    }
    std::error_code path_error;
    const auto status = std::filesystem::status(input_path, path_error);
    if (path_error && path_error != std::errc::no_such_file_or_directory) {
        result.error_message = "Unable to inspect PDF input: " + path_error.message();
        return result;
    }
    if (!std::filesystem::exists(status)) {
        result.error_message = "PDF input does not exist: " +
                               featherdoc::detail::path_to_utf8(input_path);
        return result;
    }

    if (!std::filesystem::is_regular_file(status)) {
        result.error_message = "PDF input must be a regular file";
        return result;
    }

    ensure_pdfium_initialized();

    // PDFium explicitly requires file paths to be UTF-8 encoded.
    const auto input_string = featherdoc::detail::path_to_native_utf8(input_path);
    PdfiumDocumentPtr document(FPDF_LoadDocument(input_string.c_str(), nullptr));
    if (!document) {
        result.error_message =
            "Unable to load PDF: " + pdfium_error_to_string(FPDF_GetLastError());
        return result;
    }

    const int page_count = FPDF_GetPageCount(document.get());
    if (page_count < 0) {
        result.error_message = "Unable to count PDF pages";
        return result;
    }
    result.document.pages.reserve(static_cast<std::size_t>(page_count));
    for (int page_index = 0; page_index < page_count; ++page_index) {
        PdfiumPagePtr page(FPDF_LoadPage(document.get(), page_index));
        if (!page) {
            result.error_message =
                "Unable to load PDF page " + std::to_string(page_index);
            return result;
        }

        PdfParsedPage parsed_page;
        parsed_page.size =
            PdfPageSize{FPDF_GetPageWidth(page.get()), FPDF_GetPageHeight(page.get())};

        if (options.extract_text) {
            PdfiumTextPagePtr text_page(FPDFText_LoadPage(page.get()));
            if (!text_page) {
                result.error_message =
                    "Unable to load PDF text page " + std::to_string(page_index);
                return result;
            }

            const int char_count = FPDFText_CountChars(text_page.get());
            if (char_count < 0) {
                result.error_message = "Unable to count characters on PDF page " +
                                       std::to_string(page_index + 1);
                return result;
            }
            append_page_characters(text_page.get(), char_count, options, parsed_page);
            if (parsed_page.text_spans.empty() && char_count > 0) {
                std::vector<unsigned short> page_text(
                    static_cast<std::size_t>(char_count) + 1U, 0U);
                const int copied = FPDFText_GetText(
                    text_page.get(), 0, char_count, page_text.data());
                if (copied < 0 || static_cast<std::size_t>(copied) > page_text.size()) {
                    result.error_message = "Invalid text length on PDF page " +
                                           std::to_string(page_index + 1);
                    return result;
                }
                if (copied > 1) {
                    PdfParsedTextSpan span;
                    append_utf16_to_utf8(span.text, page_text,
                                         static_cast<std::size_t>(copied - 1));
                    if (!span.text.empty()) {
                        parsed_page.text_spans.push_back(std::move(span));
                    }
                }
            }
            PdfParsedPage object_text_page;
            PageMarks marks;
            append_page_object_text_spans(
                page.get(), text_page.get(), object_text_page, options, marks);
            const bool use_object_spans =
                needs_marked_text(parsed_page, object_text_page, marks) ||
                should_prefer_text_object_spans(parsed_page.text_spans,
                                                object_text_page.text_spans);
            if (use_object_spans) {
                parsed_page.text_spans =
                    std::move(object_text_page.text_spans);
            }
            if (options.extract_geometry) {
                enrich_text_structure(parsed_page);
            }
        }

        result.document.pages.push_back(std::move(parsed_page));
    }

    result.success = true;
    return result;
}

}  // namespace featherdoc::pdf
