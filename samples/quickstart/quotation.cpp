#include <featherdoc.hpp>

#include <iostream>
#include <string>

int main() {
    featherdoc::Document doc{"quotation-template.docx"};
    if (auto error = doc.open()) {
        std::cerr << error.message() << ' ' << doc.last_error().detail << '\n';
        return 1;
    }
    const auto result = doc.body_template().fill_bookmarks({
        {"reference", "FD-2026-0410"}, {"issued", "2026-04-10"},
        {"client", "上海星羽科技有限公司"}, {"expires", "2026-05-10"},
        {"qty1", "1"}, {"amount1", "3,200.00"},
        {"qty2", "4"}, {"amount2", "6,800.00"},
        {"qty3", "2"}, {"amount3", "2,800.00"},
        {"total", "12,800.00"},
    });
    if (!result || result.replaced != result.requested) {
        std::cerr << "Check the bookmark names in the quotation template\n";
        return 1;
    }
    if (auto error = doc.save_as("quotation.docx")) {
        std::cerr << error.message() << ' ' << doc.last_error().detail << '\n';
        return 1;
    }
    featherdoc::Document check{"quotation.docx"};
    if (auto error = check.open()) {
        std::cerr << error.message() << '\n';
        return 1;
    }
    const auto client = check.tables().find_cell(1, 0);
    if (!client || client->get_text().find("上海星羽科技有限公司") == std::string::npos) {
        std::cerr << "Missing client in the saved quotation\n";
        return 1;
    }
    std::cout << "Verified quotation.docx\n";
}
