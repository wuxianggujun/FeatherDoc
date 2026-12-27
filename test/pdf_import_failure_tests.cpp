#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#if defined(FEATHERDOC_IMPORT_TEST_WITH_WRITER)
#include "pdf_import_test_support.hpp"
#endif

#include <featherdoc/pdf/pdf_document_importer.hpp>

#include <filesystem>

#if defined(FEATHERDOC_IMPORT_TEST_WITH_WRITER)
TEST_CASE("PDF text importer classifies disabled text extraction") {
    const auto input_path = featherdoc::test_support::write_import_structure_pdf(
        "featherdoc-pdf-import-disabled-text.pdf");

    featherdoc::Document document;
    featherdoc::pdf::PdfDocumentImportOptions options;
    options.parse_options.extract_text = false;

    const auto import_result =
        featherdoc::pdf::import_pdf_text_document(input_path, document, options);
    CHECK_FALSE(import_result.success);
    CHECK_EQ(import_result.failure_kind,
             featherdoc::pdf::PdfDocumentImportFailureKind::
                 extract_text_disabled);
    CHECK(featherdoc::test_support::contains_text(
        import_result.error_message, "extract_text=true"));
    CHECK(document.inspect_body_blocks().empty());
}

TEST_CASE("PDF text importer classifies disabled geometry extraction") {
    const auto input_path = featherdoc::test_support::write_import_structure_pdf(
        "featherdoc-pdf-import-disabled-geometry.pdf");

    featherdoc::Document document;
    featherdoc::pdf::PdfDocumentImportOptions options;
    options.parse_options.extract_geometry = false;

    const auto import_result =
        featherdoc::pdf::import_pdf_text_document(input_path, document, options);
    CHECK_FALSE(import_result.success);
    CHECK_EQ(import_result.failure_kind,
             featherdoc::pdf::PdfDocumentImportFailureKind::
                 extract_geometry_disabled);
    CHECK(featherdoc::test_support::contains_text(
        import_result.error_message, "extract_geometry=true"));
    CHECK(document.inspect_body_blocks().empty());
}

TEST_CASE("PDF text importer classifies PDFs without text paragraphs") {
    const auto input_path = featherdoc::test_support::write_blank_pdf(
        "featherdoc-pdf-import-no-text.pdf");

    featherdoc::Document document;
    const auto import_result =
        featherdoc::pdf::import_pdf_text_document(input_path, document);

    CHECK_FALSE(import_result.success);
    CHECK_EQ(import_result.failure_kind,
             featherdoc::pdf::PdfDocumentImportFailureKind::no_text_paragraphs);
    CHECK(featherdoc::test_support::contains_text(
        import_result.error_message, "text paragraphs only"));
}

TEST_CASE("PDF text importer classifies image-only pages without text paragraphs") {
    const auto input_path =
        featherdoc::test_support::write_image_only_placeholder_pdf(
            "featherdoc-pdf-import-image-only-placeholder.pdf");

    featherdoc::Document document;
    const auto import_result =
        featherdoc::pdf::import_pdf_text_document(input_path, document);

    CHECK_FALSE(import_result.success);
    CHECK_EQ(import_result.failure_kind,
             featherdoc::pdf::PdfDocumentImportFailureKind::no_text_paragraphs);
    CHECK(featherdoc::test_support::contains_text(
        import_result.error_message, "text paragraphs only"));
}

TEST_CASE("PDF text importer classifies detected table candidates") {
    const auto input_path = featherdoc::test_support::write_table_like_grid_pdf(
        "featherdoc-pdf-import-table-candidate.pdf");

    featherdoc::Document document;
    const auto import_result =
        featherdoc::pdf::import_pdf_text_document(input_path, document);

    CHECK_FALSE(import_result.success);
    CHECK_EQ(
        import_result.failure_kind,
        featherdoc::pdf::PdfDocumentImportFailureKind::
            table_candidates_detected);
    CHECK(featherdoc::test_support::contains_text(
        import_result.error_message, "table-like structure candidates"));
}

#endif

TEST_CASE("PDF text importer classifies parse failures") {
    featherdoc::Document document;
    const auto import_result = featherdoc::pdf::import_pdf_text_document(
        std::filesystem::current_path() / "missing-import-source.pdf", document);

    CHECK_FALSE(import_result.success);
    CHECK_EQ(import_result.failure_kind,
             featherdoc::pdf::PdfDocumentImportFailureKind::parse_failed);
    CHECK_NE(import_result.error_message.find("does not exist"), std::string::npos);
}

TEST_CASE("Importing a parsed PDF replaces the document only on success") {
    using namespace featherdoc::pdf;
    const auto path = std::filesystem::path{"pdf-import-rollback.docx"};
    featherdoc::Document document{path};
    REQUIRE_FALSE(document.create_empty());
    auto original = document.paragraphs();
    auto run = original.add_run("unsaved");
    REQUIRE(run.valid());
    PdfDocumentImporter importer;
    PdfParsedDocument parsed;
    auto &page = parsed.pages.emplace_back();
    const auto blank = importer.import_parsed_document(parsed, document);
    CHECK_EQ(blank.failure_kind, PdfDocumentImportFailureKind::no_text_paragraphs);
    CHECK(document.is_open());
    CHECK_EQ(document.path(), path);
    REQUIRE(original.valid());
    REQUIRE(run.valid());
    CHECK_EQ(run.get_text(), "unsaved");

    page.paragraphs.emplace_back().text = "ready";
    page.table_candidates.emplace_back();
    PdfDocumentImportOptions options;
    options.import_table_candidates_as_tables = true;
    const auto partial = importer.import_parsed_document(parsed, document, options);
    CHECK_EQ(partial.failure_kind, PdfDocumentImportFailureKind::document_population_failed);
    CHECK_EQ(partial.paragraphs_imported, 1U);
    REQUIRE(run.valid());
    CHECK_EQ(run.get_text(), "unsaved");
    CHECK_EQ(document.path(), path);

    page.table_candidates.clear();
    const auto retry = importer.import_parsed_document(parsed, document);
    REQUIRE_MESSAGE(retry.success, retry.error_message);
    CHECK_EQ(document.path(), path);
    CHECK_FALSE(run.valid());
    CHECK_FALSE(original.valid());
    CHECK_EQ(document.paragraphs().runs().get_text(), "ready");
}

TEST_CASE("PDF content block errors cannot silently drop text or replace the document") {
    using namespace featherdoc::pdf;
    featherdoc::Document document;
    REQUIRE_FALSE(document.create_empty());
    auto run = document.paragraphs().add_run("unsaved");
    PdfDocumentImporter importer;
    PdfDocumentImportOptions options;
    options.import_table_candidates_as_tables = true;
    for (auto kind : {PdfParsedContentBlockKind::paragraph,
                      PdfParsedContentBlockKind::table_candidate}) {
        PdfParsedDocument parsed;
        parsed.pages.emplace_back().paragraphs.emplace_back().text = "first page";
        auto &page = parsed.pages.emplace_back();
        page.paragraphs.emplace_back().text = "valid";
        page.content_blocks.emplace_back();
        page.content_blocks.push_back({kind, {}, 2U});
        auto result = importer.import_parsed_document(parsed, document, options);
        CHECK_EQ(result.failure_kind, PdfDocumentImportFailureKind::document_population_failed);
        CHECK_NE(result.error_message.find("page 2"), std::string::npos);
        REQUIRE(run.valid());
        CHECK_EQ(run.get_text(), "unsaved");
    }
}

TEST_CASE("A blank PDF page separates similar tables and later pages can continue again") {
    using namespace featherdoc::pdf;
    PdfParsedPage page;
    page.size = PdfPageSize::letter_portrait();
    auto &table = page.table_candidates.emplace_back();
    table.bounds = {72., 720., 360., 40.};
    table.column_anchor_x_points = {72., 192., 312.};
    for (unsigned row = 0; row < 2; ++row) {
        auto &cells = table.rows.emplace_back().cells;
        for (unsigned col = 0; col < 3; ++col) {
            auto &cell = cells.emplace_back();
            cell.column_index = col;
            cell.has_text = true;
            cell.text = "row" + std::to_string(row);
        }
    }
    PdfDocumentImporter importer;
    PdfDocumentImportOptions options;
    options.import_table_candidates_as_tables = true;
    const auto path = std::filesystem::path{"pdf-blank-page.docx"};
    featherdoc::Document doc{path};
    PdfParsedDocument parsed;
    parsed.pages = {page, {}, page, page};
    auto result = importer.import_parsed_document(parsed, doc, options);
    REQUIRE_MESSAGE(result.success, result.error_message);
    CHECK_EQ(result.tables_imported, 2U);
    const auto &d = result.table_continuation_diagnostics;
    REQUIRE_EQ(d.size(), 3U);
    CHECK_EQ(d[1].blocker, PdfTableContinuationBlocker::no_previous_table);
    CHECK_EQ(d[2].disposition, PdfTableContinuationDisposition::merged_with_previous_table);
    parsed.pages[0].table_candidates[0].column_anchor_x_points.pop_back();
    const auto invalid = importer.import_parsed_document(parsed, doc, options);
    CHECK_EQ(invalid.failure_kind, PdfDocumentImportFailureKind::document_population_failed);
    REQUIRE_FALSE(doc.save());
    featherdoc::Document reopened{path};
    REQUIRE_FALSE(reopened.open());
    const auto first = reopened.inspect_table(0U);
    const auto second = reopened.inspect_table(1U);
    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK_EQ(first->row_count, 2U);
    CHECK_EQ(second->row_count, 4U);
    std::filesystem::remove(path);
}
