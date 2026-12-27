cmake_minimum_required(VERSION 3.20)
project(FeatherDocPdf LANGUAGES C CXX)

option(FEATHERDOC_BUILD_PDF "Build the experimental PDFio writer" OFF)
option(FEATHERDOC_BUILD_PDF_IMPORT "Build the experimental PDFium importer" OFF)
if(NOT FEATHERDOC_BUILD_PDF AND NOT FEATHERDOC_BUILD_PDF_IMPORT)
    message(STATUS "No PDF modules selected. Set FEATHERDOC_BUILD_PDF or FEATHERDOC_BUILD_PDF_IMPORT to ON.")
    return()
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Core)

if(MSVC)
    add_compile_options(/utf-8)
    add_link_options(/INCREMENTAL:NO)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/FeatherDocPdfTargets.cmake")
