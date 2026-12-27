#include <featherdoc/pdf/pdf_document_importer.hpp>

#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    namespace fs = std::filesystem;
    const auto input = argc > 1 ? fs::path(argv[1])
                                : fs::path("featherdoc-install-pdf-smoke.pdf");
    const auto output = argc > 2 ? fs::path(argv[2]) : fs::path("imported.docx");
    featherdoc::Document document{output};
    featherdoc::pdf::PdfDocumentImporter importer;
    const auto result = importer.import_text(input, document);
    if (!result || result.paragraphs_imported == 0) {
        std::cerr << "Import failed: " << result.error_message << '\n';
        return 1;
    }
    if (auto error = document.save()) {
        std::cerr << error.message() << '\n';
        return 1;
    }
    featherdoc::Document reopened{output};
    if (auto error = reopened.open()) {
        std::cerr << error.message() << '\n';
        return 1;
    }
    std::string text;
    for (auto paragraph = reopened.paragraphs(); paragraph.has_next(); paragraph.next()) {
        for (auto run = paragraph.runs(); run.has_next(); run.next()) {
            text += run.get_text();
        }
    }
    if (text.find("Installed FeatherDoc::Pdf component smoke") == std::string::npos) {
        std::cerr << "Missing writer fixture text in imported.docx: " << text << '\n';
        return 1;
    }
    std::cout << "Verified PDF text in imported.docx\n";
}
