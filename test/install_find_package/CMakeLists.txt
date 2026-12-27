cmake_minimum_required(VERSION 3.20)

project(FeatherDocInstallSmoke LANGUAGES CXX)

# This consumer must configure on a machine with no PDF dependencies.
foreach(package IN ITEMS PDFium PNG Freetype harfbuzz ZLIB)
    set(CMAKE_DISABLE_FIND_PACKAGE_${package} TRUE)
endforeach()
find_package(FeatherDoc 1.13.2 CONFIG REQUIRED COMPONENTS Core)
if(TARGET FeatherDoc::Pdf OR TARGET FeatherDoc::PdfImport OR
   FeatherDoc_WITH_PDF OR FeatherDoc_WITH_PDF_IMPORT)
    message(FATAL_ERROR "A Core request loaded PDF support.")
endif()

# Isolate the probe from any machine-wide add-on installation.
set(CMAKE_DISABLE_FIND_PACKAGE_FeatherDocPdf TRUE)
find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Word OPTIONAL_COMPONENTS Pdf PdfImport)
if(NOT TARGET FeatherDoc::Word OR FeatherDoc_Pdf_FOUND OR FeatherDoc_PdfImport_FOUND)
    message(FATAL_ERROR "Word must work without either optional PDF component.")
endif()
foreach(component IN ITEMS Pdf PdfImport)
    find_package(FeatherDoc CONFIG QUIET COMPONENTS ${component})
    if(FeatherDoc_FOUND)
        message(FATAL_ERROR "Core unexpectedly satisfied required component ${component}.")
    endif()
endforeach()
find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Core)

add_executable(featherdoc_install_smoke main.cpp)
target_link_libraries(featherdoc_install_smoke PRIVATE FeatherDoc::Core)
target_compile_features(featherdoc_install_smoke PRIVATE cxx_std_20)

set_target_properties(
    featherdoc_install_smoke
    PROPERTIES
        CXX_EXTENSIONS NO
        CXX_STANDARD_REQUIRED YES
)
