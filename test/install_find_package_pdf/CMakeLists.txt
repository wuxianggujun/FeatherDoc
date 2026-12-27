cmake_minimum_required(VERSION 3.20)

project(FeatherDocInstallPdfSmoke LANGUAGES CXX)

option(TEST_LEGACY_COMPONENT "Exercise the original FeatherDoc component request" OFF)
option(TEST_IMPORT "Exercise only the importer" OFF)
if(TEST_IMPORT)
    set(component PdfImport)
else()
    set(component Pdf)
    set(CMAKE_DISABLE_FIND_PACKAGE_PDFium TRUE)
endif()
if(TEST_LEGACY_COMPONENT)
    find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Core ${component})
else()
    find_package(FeatherDocPdf CONFIG REQUIRED COMPONENTS ${component})
endif()
if(TEST_IMPORT)
    if(NOT TARGET FeatherDoc::Core OR TARGET FeatherDoc::Pdf OR NOT TARGET FeatherDoc::PdfImport)
        message(FATAL_ERROR "An import-only request must load Core and PdfImport only.")
    endif()
    add_executable(featherdoc_install_import_smoke import.cpp)
    target_link_libraries(featherdoc_install_import_smoke PRIVATE FeatherDoc::PdfImport)
    if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.21)
        set(copy_script "${CMAKE_CURRENT_BINARY_DIR}/copy_import_runtime_$<CONFIG>.cmake")
        file(GENERATE OUTPUT "${copy_script}" CONTENT [=[
set(runtime_dlls "$<TARGET_RUNTIME_DLLS:featherdoc_install_import_smoke>")
if(runtime_dlls)
    file(COPY ${runtime_dlls} DESTINATION "$<TARGET_FILE_DIR:featherdoc_install_import_smoke>")
endif()
]=])
        add_custom_command(TARGET featherdoc_install_import_smoke POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -P "${copy_script}"
            VERBATIM)
    endif()
    return()
endif()

if(NOT TARGET FeatherDoc::Core OR NOT TARGET FeatherDoc::Pdf OR TARGET FeatherDoc::PdfImport)
    message(FATAL_ERROR "A writer-only request must load Core and Pdf only.")
endif()

add_executable(featherdoc_install_pdf_smoke main.cpp)
target_link_libraries(featherdoc_install_pdf_smoke PRIVATE FeatherDoc::Pdf)
target_compile_features(featherdoc_install_pdf_smoke PRIVATE cxx_std_20)

set_target_properties(
    featherdoc_install_pdf_smoke
    PROPERTIES
        CXX_EXTENSIONS NO
        CXX_STANDARD_REQUIRED YES
)
