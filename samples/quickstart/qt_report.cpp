#include <QFile>
#include <QString>

#include <featherdoc.hpp>

#include <iostream>

int main() {
    const auto path = QFile(QStringLiteral("采购报表.docx")).filesystemFileName();
    const QString customer = QStringLiteral("星海  科技");
    const QString product = QStringLiteral("文件夹");
    const int quantity = 12;

    featherdoc::Document report{path};
    if (auto error = report.create_empty()) {
        std::cerr << error.message() << ' ' << report.last_error().detail << '\n';
        return 1;
    }
    auto heading = report.paragraphs();
    if (!heading.set_alignment(featherdoc::paragraph_alignment::center) ||
        !heading.add_run("采购报表", featherdoc::formatting_flag::bold).valid()) {
        std::cerr << "Could not format the heading\n";
        return 1;
    }
    auto table = report.append_table(2, 3);
    if (!table.valid() ||
        !table.set_row_texts(0, {"客户", "品名", "数量"}) ||
        !table.set_row_texts(1, {customer.toStdString(), product.toStdString(),
                                 QString::number(quantity).toStdString()})) {
        std::cerr << "Could not populate the report table\n";
        return 1;
    }
    if (auto error = report.save()) {
        std::cerr << error.message() << ' ' << report.last_error().detail << '\n';
        return 1;
    }

    featherdoc::Document check{path};
    if (auto error = check.open()) {
        std::cerr << error.message() << ' ' << check.last_error().detail << '\n';
        return 1;
    }
    const auto cell = check.tables().find_cell(1, 0);
    if (!cell || QString::fromStdString(cell->get_text()) != customer) {
        std::cerr << "Customer name changed after reopening the report\n";
        return 1;
    }
    std::cout << "Verified Qt report\n";
}
