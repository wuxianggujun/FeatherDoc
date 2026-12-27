# Only export targets with dependencies a downstream build can rediscover.
# All PDF artifacts require an explicit --component FeatherDocPdf install.
# A shared add-on links private libraries at build time. Only a static
# consumer needs their CMake targets in the installed link interface.
set(FEATHERDOC_PDF_LINK_STATIC OFF)
if(NOT BUILD_SHARED_LIBS)
    set(FEATHERDOC_PDF_LINK_STATIC ON)
endif()
set(FEATHERDOC_INSTALLS_PDF OFF)
set(FEATHERDOC_INSTALLS_PDF_IMPORT OFF)
if(FEATHERDOC_BUILD_PDF AND FEATHERDOC_PDF_WRITER_PACKAGES_AVAILABLE)
    set(FEATHERDOC_INSTALLS_PDF ON)
elseif(FEATHERDOC_BUILD_PDF)
    message(STATUS "FeatherDoc::Pdf is build-tree only. Its dependencies need discoverable packages for installation.")
endif()
if(FEATHERDOC_BUILD_PDF_IMPORT AND FEATHERDOC_RESOLVED_PDFIUM_PROVIDER STREQUAL "package")
    set(FEATHERDOC_INSTALLS_PDF_IMPORT ON)
elseif(FEATHERDOC_BUILD_PDF_IMPORT)
    message(STATUS "FeatherDoc::PdfImport is build-tree only. Installation requires a PDFium package.")
endif()
if(NOT FEATHERDOC_INSTALLS_PDF AND NOT FEATHERDOC_INSTALLS_PDF_IMPORT)
    return()
endif()

set(FEATHERDOC_PDF_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/FeatherDocPdf")
set(FEATHERDOC_PDF_DATADIR "${CMAKE_INSTALL_DATADIR}/FeatherDocPdf")
set(FEATHERDOC_PDF_HEADERS "${FEATHERDOC_PDF_ROOT}/include/featherdoc/pdf")
set(pdf_headers
    "${FEATHERDOC_PDF_HEADERS}/pdf_glyph_run.hpp"
    "${FEATHERDOC_PDF_HEADERS}/pdf_interfaces.hpp"
    "${FEATHERDOC_PDF_HEADERS}/pdf_layout.hpp")

function(featherdoc_install_pdf_target target)
    install(TARGETS ${target} EXPORT ${target}Targets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
            COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
            COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
            COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL)
    install(EXPORT ${target}Targets NAMESPACE FeatherDoc::
        DESTINATION "${FEATHERDOC_PDF_CMAKEDIR}"
        COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL)
endfunction()

if(FEATHERDOC_INSTALLS_PDF)
    featherdoc_install_pdf_target(FeatherDocPdf)
    if(FEATHERDOC_PDF_LINK_STATIC AND FEATHERDOC_PDF_WITH_HARFBUZZ)
        install(FILES "${CMAKE_CURRENT_LIST_DIR}/FeatherDocPdfHarfBuzz.cmake"
            DESTINATION "${FEATHERDOC_PDF_CMAKEDIR}"
            COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL)
    endif()
    list(APPEND pdf_headers
        "${FEATHERDOC_PDF_HEADERS}/pdf_document_adapter.hpp"
        "${FEATHERDOC_PDF_HEADERS}/pdf_font_resolver.hpp"
        "${FEATHERDOC_PDF_HEADERS}/pdf_font_subset.hpp"
        "${FEATHERDOC_PDF_HEADERS}/pdf_text_metrics.hpp"
        "${FEATHERDOC_PDF_HEADERS}/pdf_text_shaper.hpp"
        "${FEATHERDOC_PDF_HEADERS}/pdf_writer.hpp")
    install(FILES
        "${FEATHERDOC_RESOLVED_PDFIO_SOURCE_DIR}/LICENSE"
        "${FEATHERDOC_RESOLVED_PDFIO_SOURCE_DIR}/NOTICE"
        DESTINATION "${FEATHERDOC_PDF_DATADIR}/thirdparty/pdfio"
        COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL OPTIONAL)
endif()
if(FEATHERDOC_INSTALLS_PDF_IMPORT)
    featherdoc_install_pdf_target(FeatherDocPdfImport)
    list(APPEND pdf_headers
        "${FEATHERDOC_PDF_HEADERS}/pdf_document_importer.hpp"
        "${FEATHERDOC_PDF_HEADERS}/pdf_parser.hpp")
endif()
install(FILES ${pdf_headers} DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/featherdoc/pdf"
    COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL)

configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/FeatherDocPdfConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/FeatherDocPdfConfig.cmake"
    INSTALL_DESTINATION "${FEATHERDOC_PDF_CMAKEDIR}")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/FeatherDocPdfConfigVersion.cmake"
    VERSION "${FeatherDoc_VERSION}" COMPATIBILITY SameMinorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/FeatherDocPdfConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/FeatherDocPdfConfigVersion.cmake"
    DESTINATION "${FEATHERDOC_PDF_CMAKEDIR}"
    COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL)

# The bilingual site is maintained in the parent repository.
install(FILES "${FEATHERDOC_PDF_ROOT}/../docs/en/api/pdf_workflow.rst"
    DESTINATION "${FEATHERDOC_PDF_DATADIR}/docs/en/api"
    COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL OPTIONAL)
install(FILES "${FEATHERDOC_PDF_ROOT}/../docs/zh-CN/api/pdf_workflow.rst"
    DESTINATION "${FEATHERDOC_PDF_DATADIR}/docs/zh-CN/api"
    COMPONENT FeatherDocPdf EXCLUDE_FROM_ALL OPTIONAL)
