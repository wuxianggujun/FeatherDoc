struct PdfiumDocumentCloser {
    void operator()(FPDF_DOCUMENT document) const {
        if (document != nullptr) {
            FPDF_CloseDocument(document);
        }
    }
};

struct PdfiumPageCloser {
    void operator()(FPDF_PAGE page) const {
        if (page != nullptr) {
            FPDF_ClosePage(page);
        }
    }
};

struct PdfiumTextPageCloser {
    void operator()(FPDF_TEXTPAGE text_page) const {
        if (text_page != nullptr) {
            FPDFText_ClosePage(text_page);
        }
    }
};

using PdfiumDocumentPtr =
    std::unique_ptr<std::remove_pointer_t<FPDF_DOCUMENT>, PdfiumDocumentCloser>;
using PdfiumPagePtr =
    std::unique_ptr<std::remove_pointer_t<FPDF_PAGE>, PdfiumPageCloser>;
using PdfiumTextPagePtr =
    std::unique_ptr<std::remove_pointer_t<FPDF_TEXTPAGE>, PdfiumTextPageCloser>;

struct TextCluster {
    std::string text;
    PdfRect bounds;
};

struct CandidateLine {
    std::size_t line_index{0U};
    std::vector<TextCluster> clusters;
    double center_y{0.0};
};

struct PdfiumLibrary {
    PdfiumLibrary() {
        FPDF_InitLibrary();
    }

    ~PdfiumLibrary() {
        FPDF_DestroyLibrary();
    }

    PdfiumLibrary(const PdfiumLibrary &) = delete;
    PdfiumLibrary &operator=(const PdfiumLibrary &) = delete;
};

void ensure_pdfium_initialized() {
    static PdfiumLibrary library;
}

[[nodiscard]] std::string pdfium_error_to_string(unsigned long error_code) {
    switch (error_code) {
    case FPDF_ERR_SUCCESS:
        return "success";
    case FPDF_ERR_UNKNOWN:
        return "unknown error";
    case FPDF_ERR_FILE:
        return "file access or format error";
    case FPDF_ERR_FORMAT:
        return "invalid PDF format";
    case FPDF_ERR_PASSWORD:
        return "password is required or incorrect";
    case FPDF_ERR_SECURITY:
        return "unsupported security scheme";
    case FPDF_ERR_PAGE:
        return "page not found or content error";
    default:
        return "unrecognized PDFium error " + std::to_string(error_code);
    }
}

[[nodiscard]] bool is_surrogate_pair(std::uint32_t high, std::uint32_t low) {
    return high >= 0xD800U && high <= 0xDBFFU &&
           low >= 0xDC00U && low <= 0xDFFFU;
}

[[nodiscard]] std::uint32_t decode_surrogate_pair(std::uint32_t high,
                                                   std::uint32_t low) {
    return 0x10000U + ((high - 0xD800U) << 10U) + (low - 0xDC00U);
}

void append_utf8(std::string &output, std::uint32_t codepoint) {
    if ((codepoint >= 0xD800U && codepoint <= 0xDFFFU) || codepoint > 0x10FFFFU) {
        codepoint = 0xFFFDU;
    }
    if (codepoint <= 0x7F) {
        output.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        output.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        output.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0x10FFFF) {
        output.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

[[nodiscard]] std::optional<PdfRect> character_bounds(FPDF_TEXTPAGE page,
                                                       int index) {
    double left{}, right{}, bottom{}, top{};
    if (!FPDFText_GetCharBox(page, index, &left, &right, &bottom, &top)) {
        return std::nullopt;
    }
    return PdfRect{left, bottom, right - left, top - bottom};
}

void append_utf16_to_utf8(std::string &output,
                          const std::vector<FPDF_WCHAR> &text,
                          std::size_t char_count) {
    for (std::size_t index = 0; index < char_count; ++index) {
        const auto value = static_cast<std::uint32_t>(text[index]);
        if (value == 0U) {
            continue;
        }

        if (index + 1U < char_count && is_surrogate_pair(value, text[index + 1U])) {
            append_utf8(output, decode_surrogate_pair(value, text[++index]));
            continue;
        }
        append_utf8(output, value);
    }
}

[[nodiscard]] std::size_t visible_text_byte_count(std::string_view text) {
    std::size_t count = 0U;
    for (const unsigned char ch : text) {
        if (!std::isspace(ch)) {
            ++count;
        }
    }

    return count;
}

[[nodiscard]] std::size_t
visible_text_byte_count(const std::vector<PdfParsedTextSpan> &spans) {
    std::size_t count = 0U;
    for (const auto &span : spans) {
        count += visible_text_byte_count(span.text);
    }

    return count;
}

[[nodiscard]] bool should_prefer_text_object_spans(
    const std::vector<PdfParsedTextSpan> &char_spans,
    const std::vector<PdfParsedTextSpan> &object_spans) {
    const auto object_visible = visible_text_byte_count(object_spans);
    if (object_visible == 0U) {
        return false;
    }

    const auto char_visible = visible_text_byte_count(char_spans);
    if (char_visible == 0U) {
        return true;
    }

    return object_visible >= char_visible + 8U &&
           object_visible >= char_visible * 2U;
}

[[nodiscard]] std::vector<std::string> split_utf8_characters(
    std::string_view text) {
    std::vector<std::string> characters;
    characters.reserve(text.size());

    for (std::size_t index = 0U; index < text.size();) {
        const auto lead = static_cast<unsigned char>(text[index]);
        std::size_t length = 1U;
        if ((lead & 0xE0U) == 0xC0U) {
            length = 2U;
        } else if ((lead & 0xF0U) == 0xE0U) {
            length = 3U;
        } else if ((lead & 0xF8U) == 0xF0U) {
            length = 4U;
        }
        if (index + length > text.size()) {
            length = 1U;
        }

        characters.emplace_back(text.substr(index, length));
        index += length;
    }

    return characters;
}

[[nodiscard]] std::string read_text_object_text(FPDF_PAGEOBJECT text_object,
                                                FPDF_TEXTPAGE text_page) {
    const unsigned long byte_count =
        FPDFTextObj_GetText(text_object, text_page, nullptr, 0);
    if (byte_count <= sizeof(FPDF_WCHAR) || byte_count % sizeof(FPDF_WCHAR) != 0U) {
        return {};
    }

    const auto char_capacity = byte_count / sizeof(FPDF_WCHAR);
    std::vector<FPDF_WCHAR> buffer(char_capacity, 0);
    const unsigned long copied =
        FPDFTextObj_GetText(text_object, text_page, buffer.data(), byte_count);
    if (copied <= sizeof(FPDF_WCHAR) || copied % sizeof(FPDF_WCHAR) != 0U ||
        copied > byte_count) {
        return {};
    }

    const auto copied_chars =
        static_cast<std::size_t>(copied / sizeof(FPDF_WCHAR));
    std::string output;
    output.reserve(copied_chars);
    append_utf16_to_utf8(output, buffer, copied_chars);
    return output;
}

// Mark handles are owned by the loaded page. A single marked run can
// contain many positioned glyphs. Different runs may have identical text.
struct PageMarks {
    FPDF_PAGEOBJECTMARK previous{};
    std::vector<std::size_t> spans;
    bool merged_bounds{false};
};

void expand_rect(PdfRect &target, const PdfRect &candidate);

[[nodiscard]] std::string read_unicode_actual_text(FPDF_PAGEOBJECTMARK mark) {
    // GetParamStringValue can reinterpret individual bytes in a PDF text
    // string. Decode a Unicode BOM explicitly and leave other encodings to
    // PDFium's normal character and text-object extraction.
    unsigned long size = 0;
    if (!FPDFPageObjMark_GetParamBlobValue(mark, "ActualText", nullptr, 0,
                                           &size) ||
        size < 4UL || size % 2UL != 0UL) {
        return {};
    }
    std::vector<unsigned char> bytes(size);
    unsigned long copied = 0;
    if (!FPDFPageObjMark_GetParamBlobValue(mark, "ActualText", bytes.data(),
                                           size, &copied) || copied != size) {
        return {};
    }
    const bool little = bytes[0] == 0xFFU && bytes[1] == 0xFEU;
    if (!little && !(bytes[0] == 0xFEU && bytes[1] == 0xFFU)) {
        return {};
    }
    std::vector<FPDF_WCHAR> units;
    units.reserve(size / 2U - 1U);
    for (std::size_t i = 2U; i < size; i += 2U) {
        const auto high = bytes[i + (little ? 1U : 0U)];
        const auto low = bytes[i + (little ? 0U : 1U)];
        units.push_back(static_cast<FPDF_WCHAR>((high << 8U) | low));
    }
    std::string text;
    append_utf16_to_utf8(text, units, units.size());
    return text;
}

[[nodiscard]] bool needs_marked_text(
    const PdfParsedPage &characters, const PdfParsedPage &objects,
    const PageMarks &marks) {
    if (marks.merged_bounds) {
        return true;
    }
    if (marks.spans.empty()) {
        return false;
    }
    // Retain PDFium's character boxes and inferred spacing when the marked
    // text is already present in logical order, including repeated labels.
    std::string text;
    for (const auto &span : characters.text_spans) {
        text += span.text;
    }
    std::size_t offset = 0;
    for (const auto index : marks.spans) {
        const auto &expected = objects.text_spans[index].text;
        const auto pos = text.find(expected, offset);
        if (pos == std::string::npos) {
            return true;
        }
        offset = pos + expected.size();
    }
    return false;
}

void append_text_object_span(FPDF_PAGEOBJECT text_object,
                             FPDF_TEXTPAGE text_page,
                             PdfParsedPage &page,
                             const PdfParseOptions &options,
                             PageMarks &marks) {
    PdfParsedTextSpan span;
    FPDF_PAGEOBJECTMARK current{};
    const int count = FPDFPageObj_CountMarks(text_object);
    for (int i = 0; i < count; ++i) {
        auto *mark = FPDFPageObj_GetMark(text_object, static_cast<unsigned long>(i));
        if (!mark) {
            continue;
        }
        if (mark == marks.previous) {
            current = mark;
            break;
        }
        auto value = read_unicode_actual_text(mark);
        if (visible_text_byte_count(value) > 0U) {
            current = mark;
            span.text = std::move(value);
            break;
        }
    }
    if (!current) {
        marks.previous = nullptr;
        span.text = read_text_object_text(text_object, text_page);
        if (span.text.empty()) {
            return;
        }
    }

    float font_size = 0.0F;
    if (FPDFTextObj_GetFontSize(text_object, &font_size)) {
        span.font_size_points = static_cast<double>(font_size);
    }

    if (options.extract_geometry) {
        float left = 0.0F;
        float right = 0.0F;
        float bottom = 0.0F;
        float top = 0.0F;
        if (FPDFPageObj_GetBounds(text_object, &left, &bottom, &right,
                                  &top)) {
            span.bounds =
                PdfRect{left, bottom, right - left, top - bottom};
        }
    }

    if (current) {
        if (current == marks.previous) {
            if (span.bounds.width_points > 0.0 || span.bounds.height_points > 0.0) {
                expand_rect(page.text_spans.back().bounds, span.bounds);
                marks.merged_bounds = true;
            }
            return;
        }
        marks.previous = current;
        marks.spans.push_back(page.text_spans.size());
        page.text_spans.push_back(std::move(span));
        return;
    }
    if (!options.extract_geometry ||
        span.bounds.width_points <= 0.0 || span.text.size() <= 1U) {
        page.text_spans.push_back(std::move(span));
        return;
    }

    const auto characters = split_utf8_characters(span.text);
    if (characters.size() <= 1U) {
        page.text_spans.push_back(std::move(span));
        return;
    }

    const double character_width =
        span.bounds.width_points / static_cast<double>(characters.size());
    for (std::size_t index = 0U; index < characters.size(); ++index) {
        PdfParsedTextSpan character_span;
        character_span.text = characters[index];
        character_span.font_size_points = span.font_size_points;
        character_span.bounds =
            PdfRect{span.bounds.x_points +
                        character_width * static_cast<double>(index),
                    span.bounds.y_points, character_width,
                    span.bounds.height_points};
        page.text_spans.push_back(std::move(character_span));
    }
}

void append_text_object_spans(FPDF_PAGEOBJECT page_object,
                              FPDF_TEXTPAGE text_page,
                              PdfParsedPage &page,
                              const PdfParseOptions &options,
                              PageMarks &marks,
                              int depth = 0) {
    if (page_object == nullptr || depth > 8) {
        return;
    }

    const int object_type = FPDFPageObj_GetType(page_object);
    if (object_type == FPDF_PAGEOBJ_TEXT) {
        append_text_object_span(page_object, text_page, page, options,
                                marks);
        return;
    }

    if (object_type != FPDF_PAGEOBJ_FORM) {
        return;
    }

    const int child_count = FPDFFormObj_CountObjects(page_object);
    for (int child_index = 0; child_index < child_count; ++child_index) {
        append_text_object_spans(
            FPDFFormObj_GetObject(
                page_object, static_cast<unsigned long>(child_index)),
            text_page, page, options, marks, depth + 1);
    }
}

void append_page_object_text_spans(FPDF_PAGE page,
                                   FPDF_TEXTPAGE text_page,
                                   PdfParsedPage &parsed_page,
                                   const PdfParseOptions &options,
                                   PageMarks &marks) {
    const int object_count = FPDFPage_CountObjects(page);
    for (int object_index = 0; object_index < object_count; ++object_index) {
        append_text_object_spans(FPDFPage_GetObject(page, object_index),
                                 text_page, parsed_page, options,
                                 marks);
    }
}
