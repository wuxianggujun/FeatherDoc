#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include <featherdoc/pdf/pdf_document_importer.hpp>

#include <featherdoc/pdf/pdf_parser.hpp>

#include <fstream>
#include <limits>
#include <string_view>
#include <utility>

namespace {
using namespace featherdoc::pdf;

PdfParsedPage grid() {
    PdfParsedPage page;
    page.size = PdfPageSize::letter_portrait();
    auto &table = page.table_candidates.emplace_back();
    table.bounds = {72, 720, 300, 40};
    table.column_anchor_x_points = {72, 172, 272};
    for (int i = 0; i < 2; ++i) {
        auto &row = table.rows.emplace_back();
        for (std::size_t c = 0; c < 3; ++c) {
            row.cells.push_back({"data", {}, c, 1, 1, true});
        }
    }
    return page;
}

PdfDocumentImportResult import_grid(PdfParsedDocument input,
                                    featherdoc::Document &doc) {
    PdfDocumentImportOptions options;
    options.import_table_candidates_as_tables = true;
    return PdfDocumentImporter{}.import_parsed_document(
        std::move(input), doc, options);
}

TEST_CASE("Rejected PDF input preserves open documents and their handles") {
    featherdoc::Document doc{"existing.docx"};
    REQUIRE_FALSE(doc.create_empty());
    auto original = doc.paragraphs();
    REQUIRE(original.set_text("unsaved"));
    PdfParsedDocument input{{grid(), grid()}};
    auto &page = input.pages.back();
    auto &table = page.table_candidates.front();
    auto &first = table.rows.front().cells.front();
    SUBCASE("wrong anchor count") { table.column_anchor_x_points.pop_back(); }
    SUBCASE("bad anchor") {
        table.column_anchor_x_points.back() = std::numeric_limits<double>::infinity();
    }
    SUBCASE("duplicate cell") { first.column_index = 1; }
    SUBCASE("invalid row span") { first.row_span = 3; }
    SUBCASE("invalid column span") { first.column_span = 0; }
    SUBCASE("overlap") { first.column_span = 2; }
    SUBCASE("unavailable source") { page.content_blocks.emplace_back(); }
    SUBCASE("duplicate block") {
        page.content_blocks.resize(2, {PdfParsedContentBlockKind::table_candidate, {}, 0});
    }
    const auto result = import_grid(std::move(input), doc);
    CHECK_FALSE(result.success);
    CHECK_EQ(result.failure_kind, PdfDocumentImportFailureKind::document_population_failed);
    CHECK_EQ(result.tables_imported, 1U);
    REQUIRE(original.has_next());
    CHECK_EQ(original.runs().get_text(), "unsaved");
    CHECK_FALSE(doc.inspect_table(0));
    CHECK(doc.path() == "existing.docx");
}

TEST_CASE("Blank pages separate tables without losing the insertion point") {
    featherdoc::Document doc{"converted.docx"};
    REQUIRE_FALSE(doc.create_empty());
    auto old = doc.paragraphs();
    PdfParsedDocument input{{grid(), {}, grid(), grid()}};
    const auto result = import_grid(std::move(input), doc);
    REQUIRE_MESSAGE(result.success, result.error_message);
    CHECK_FALSE(old.has_next());
    CHECK(doc.path() == "converted.docx");
    CHECK_EQ(result.tables_imported, 2U);
    REQUIRE_EQ(result.table_continuation_diagnostics.size(), 3U);
    CHECK_FALSE(result.table_continuation_diagnostics[1].has_previous_table);
    CHECK(result.table_continuation_diagnostics[2].has_previous_table);
    REQUIRE(doc.inspect_table(0));
    REQUIRE(doc.inspect_table(1));
    CHECK_EQ(doc.inspect_table(0)->row_count, 2U);
    CHECK_EQ(doc.inspect_table(1)->row_count, 4U);
}

TEST_CASE("PDF input paths must identify a regular file") {
    PdfiumParser parser;
    const auto directory = std::filesystem::current_path();
    auto bad = directory.native();
    bad.push_back(std::filesystem::path::value_type{});
    bad += std::filesystem::path{"name.pdf"}.native();
    CHECK_FALSE(parser.parse({}, {}).success);
    CHECK_FALSE(parser.parse(directory, {}).success);
    const auto result = parser.parse(std::filesystem::path{bad}, {});
    CHECK_FALSE(result.success);
    CHECK(result.error_message.find("NUL") != std::string::npos);
}

TEST_CASE("PDFium emits valid UTF-8 for supplementary characters without a writer") {
    // A minimal Helvetica PDF with explicit ToUnicode mappings. Keep LF bytes
    // even on Windows because the xref table stores exact byte offsets.
    constexpr std::string_view pdf =
        "%PDF-1.4\n"
        "1 0 obj\n"
        "<< /Type /Catalog /Pages 2 0 R >>\n"
        "endobj\n"
        "2 0 obj\n"
        "<< /Type /Pages /Count 1 /Kids [3 0 R] >>\n"
        "endobj\n"
        "3 0 obj\n"
        "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Resources << /Font << /F1 4 0 R >> >> /Contents 5 0 R >>\n"
        "endobj\n"
        "4 0 obj\n"
        "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /ToUnicode 6 0 R >>\n"
        "endobj\n"
        "5 0 obj\n"
        "<< /Length 36 >>\n"
        "stream\n"
        "BT /F1 14 Tf 72 720 Td (ABCDE) Tj ET\n"
        "endstream\n"
        "endobj\n"
        "6 0 obj\n"
        "<< /Length 387 >>\n"
        "stream\n"
        "/CIDInit /ProcSet findresource begin\n"
        "12 dict begin\n"
        "begincmap\n"
        "/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> def\n"
        "/CMapName /Adobe-Identity-UCS def\n"
        "/CMapType 2 def\n"
        "1 begincodespacerange\n"
        "<00> <FF>\n"
        "endcodespacerange\n"
        "5 beginbfchar\n"
        "<41> <0041>\n"
        "<42> <4E2D>\n"
        "<43> <D840DC00>\n"
        "<44> <D83DDE42>\n"
        "<45> <0042>\n"
        "endbfchar\n"
        "endcmap\n"
        "CMapName currentdict /CMap defineresource pop\n"
        "end\n"
        "end\n"
        "endstream\n"
        "endobj\n"
        "xref\n"
        "0 7\n"
        "0000000000 65535 f \n"
        "0000000009 00000 n \n"
        "0000000058 00000 n \n"
        "0000000115 00000 n \n"
        "0000000241 00000 n \n"
        "0000000328 00000 n \n"
        "0000000414 00000 n \n"
        "trailer\n"
        "<< /Size 7 /Root 1 0 R >>\n"
        "startxref\n"
        "852\n"
        "%%EOF\n";
    const auto path = std::filesystem::current_path() / "pdf-import-unicode.pdf";
    {
        std::ofstream file(path, std::ios::binary);
        file.write(pdf.data(), static_cast<std::streamsize>(pdf.size()));
        file.close();
        REQUIRE(file.good());
    }
    PdfiumParser parser;
    for (const bool geometry : {false, true}) {
        const auto result = parser.parse(path, {true, geometry});
        REQUIRE_MESSAGE(result.success, result.error_message);
        REQUIRE_EQ(result.document.pages.size(), 1U);
        std::string text;
        for (const auto &span : result.document.pages.front().text_spans) {
            text += span.text;
        }
        CHECK_EQ(text, "A\xe4\xb8\xad\xf0\xa0\x80\x80\xf0\x9f\x99\x82" "B");
    }
    std::filesystem::remove(path);
}

TEST_CASE("ActualText follows PDF page order and preserves unmarked text") {
    // Page objects are stored in order 4, 5, 6. The page tree displays 5
    // (blank), 6 (two identical marked runs), then 4 (RTL plus a footer).
    // The streams use FlateDecode and contain NUL bytes. Both the byte
    // length and the LF line endings are significant for the xref table.
    static constexpr char data[] =
        "%PDF-1.4\n"
        "1 0 obj\n"
        "<</Type/Catalog/Pages 2 0 R>>\n"
        "endobj\n"
        "2 0 obj\n"
        "<</Type/Pages/Count 3/Kids [5 0 R 6 0 R 4 0 R]>>\n"
        "endobj\n"
        "3 0 obj\n"
        "<</Type/Font/Subtype/Type1/BaseFont/Helvetica>>\n"
        "endobj\n"
        "4 0 obj\n"
        "<</Type/Page/Parent 2 0 R/MediaBox [0 0 612 792]/Resources <</Font <</F1 3 0 R>>>>/Contents 7 0 R>>\n"
        "endobj\n"
        "5 0 obj\n"
        "<</Type/Page/Parent 2 0 R/MediaBox [0 0 612 792]/Resources <</Font <</F1 3 0 R>>>>>>\n"
        "endobj\n"
        "6 0 obj\n"
        "<</Type/Page/Parent 2 0 R/MediaBox [0 0 612 792]/Resources <</Font <</F1 3 0 R>>>>/Contents 8 0 R>>\n"
        "endobj\n"
        "7 0 obj\n"
        "<</Filter/FlateDecode/Length 128>>\n"
        "stream\n"
        "\170\234\323\017\056\110\314\123\260\261\321\167\114\056\051\115"
        "\314\011\111\255\050\121\260\161\163\165\163\063\060\115\065\062"
        "\060\115\061\004\322\026\100\332\022\110\047\332\331\331\051\070"
        "\271\070\163\071\205\050\350\273\031\052\030\232\050\204\244\051"
        "\230\033\001\221\201\102\110\212\202\106\242\246\102\110\226\202"
        "\153\210\002\212\002\013\163\270\202\044\254\012\014\015\020\106"
        "\044\143\127\141\210\060\043\005\252\202\313\325\027\323\045\146"
        "\246\020\105\151\371\371\045\251\105\120\225\000\055\310\066\342"
        "\n"
        "endstream\n"
        "endobj\n"
        "8 0 obj\n"
        "<</Filter/FlateDecode/Length 129>>\n"
        "stream\n"
        "\170\234\323\017\056\110\314\123\260\261\321\167\114\056\051\115"
        "\314\011\111\255\050\121\260\161\163\165\163\063\111\063\063\060"
        "\265\064\117\111\261\060\116\111\111\065\061\262\263\263\123\160"
        "\162\161\346\162\012\121\320\167\063\124\060\064\121\010\111\123"
        "\060\067\002\042\003\205\220\024\005\215\104\115\205\220\054\005"
        "\327\020\005\024\005\026\046\160\005\111\130\025\130\232\301\025"
        "\044\143\125\140\150\140\001\127\221\002\125\301\345\352\353\314"
        "\245\117\251\313\315\114\041\246\106\041\231\012\000\005\346\102"
        "\275"
        "\n"
        "endstream\n"
        "endobj\n"
        "xref\n"
        "0 9\n"
        "0000000000 65535 f \n"
        "0000000009 00000 n \n"
        "0000000054 00000 n \n"
        "0000000118 00000 n \n"
        "0000000181 00000 n \n"
        "0000000296 00000 n \n"
        "0000000396 00000 n \n"
        "0000000511 00000 n \n"
        "0000000707 00000 n \n"
        "trailer\n"
        "<< /Size 9 /Root 1 0 R >>\n"
        "startxref\n"
        "904\n"
        "%%EOF\n";
    const auto path = std::filesystem::current_path() / "pdf-import-page-marks.pdf";
    {
        std::ofstream file(path, std::ios::binary);
        file.write(data, sizeof(data) - 1);
        file.close();
        REQUIRE(file.good());
    }
    PdfiumParser parser;
    for (const bool geometry : {false, true}) {
        const auto result = parser.parse(path, {true, geometry});
        REQUIRE_MESSAGE(result.success, result.error_message);
        const auto &pages = result.document.pages;
        REQUIRE_EQ(pages.size(), 3U);
        CHECK(pages[0].text_spans.empty());
        CHECK(pages[0].content_blocks.empty());
        const auto text = [](const PdfParsedPage &page) {
            std::string value;
            for (const auto &span : page.text_spans) {
                for (char c : span.text) {
                    if (c != '\r' && c != '\n') {
                        value.push_back(c);
                    }
                }
            }
            return value;
        };
        const std::string label = "\xe4\xbd\xa0\xe5\xa5\xbd\xf0\x9f\x99\x82";
        CHECK_EQ(text(pages[1]), label + label);
        CHECK_EQ(text(pages[2]), "\xd7\xa2\xd7\x91\xd7\xa8\xd7\x99\xd7\xaa" "footer");
        if (geometry) {
            REQUIRE_EQ(pages[1].text_lines.size(), 2U);
            CHECK_GT(pages[1].text_lines.front().bounds.width_points, 33.0);
            REQUIRE_EQ(pages[2].text_lines.size(), 2U);
            CHECK_GT(pages[2].text_lines.front().bounds.width_points, 40.0);
        }
    }
    const auto without_text = parser.parse(path, {false, true});
    REQUIRE(without_text.success);
    REQUIRE_EQ(without_text.document.pages.size(), 3U);
    for (const auto &page : without_text.document.pages) {
        CHECK(page.text_spans.empty());
        CHECK(page.content_blocks.empty());
    }
    std::filesystem::remove(path);
}
} // namespace
