#include <featherdoc.hpp>

#include <iostream>
#include <string>

int main() {
    const std::string text = "Hello, FeatherDoc!\nStatus\tReady";
    featherdoc::Document doc{"hello.docx"};
    if (auto error = doc.create_empty()) {
        std::cerr << error.message() << ' ' << doc.last_error().detail << '\n';
        return 1;
    }
    if (!doc.paragraphs().set_text(text)) {
        std::cerr << "Could not write the first paragraph\n";
        return 1;
    }
    if (auto error = doc.save()) {
        std::cerr << error.message() << ' ' << doc.last_error().detail << '\n';
        return 1;
    }

    featherdoc::Document check{"hello.docx"};
    if (auto error = check.open()) {
        std::cerr << error.message() << ' ' << check.last_error().detail << '\n';
        return 1;
    }
    if (check.paragraphs().runs().get_text() != text) {
        std::cerr << "Text changed after reopening hello.docx\n";
        return 1;
    }
    std::cout << "Verified hello.docx\n";
}
