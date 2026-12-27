#pragma once

#include "cli_test_support.hpp"
#include "pdf_import_test_support.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;

void open_imported_document(const fs::path &path,
                            featherdoc::Document &document) {
    document.set_path(path);
    REQUIRE_FALSE(document.open());
}

} // namespace
