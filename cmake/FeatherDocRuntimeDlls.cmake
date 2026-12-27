# Runtime DLL helper functions for Windows test/sample/CLI targets.
# Included from the top-level CMakeLists.txt after the core target is declared.


file(TO_CMAKE_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/FeatherDocCopyRuntimeDlls.cmake"
    FEATHERDOC_COPY_RUNTIME_DLLS_SCRIPT)

function(featherdoc_writer_runtime_targets output)
    set(targets "")
    if(FEATHERDOC_BUILD_PDF AND TARGET FeatherDocPdf)
        list(APPEND targets PNG::PNG Freetype::Freetype ZLIB::ZLIB)
        if(FEATHERDOC_PDF_WITH_HARFBUZZ)
            list(APPEND targets harfbuzz::harfbuzz harfbuzz::harfbuzz-subset)
        endif()
    endif()
    set(${output} "${targets}" PARENT_SCOPE)
endfunction()

function(featherdoc_collect_writer_runtime_dlls out_var config)
        set(copy_runtime_dlls_extra)
        featherdoc_writer_runtime_targets(writer_targets)
        foreach(runtime_target IN LISTS writer_targets)
            featherdoc_get_imported_runtime_file(runtime_dll "${runtime_target}" "${config}")
            if(NOT runtime_dll STREQUAL "")
                file(TO_CMAKE_PATH "${runtime_dll}" runtime_dll)
                list(APPEND copy_runtime_dlls_extra "${runtime_dll}")
            endif()
        endforeach()
        set(copy_runtime_companion_names
            brotlicommon.dll
            brotlidec.dll
            brotlienc.dll
        )
        foreach(runtime_dll IN LISTS copy_runtime_dlls_extra)
            get_filename_component(runtime_dir "${runtime_dll}" DIRECTORY)
            if(runtime_dir MATCHES "/[Dd][Ee][Bb][Uu][Gg]/bin$")
                set(zlib_and_bzip2 zlibd1.dll bz2d.dll)
            else()
                set(zlib_and_bzip2 zlib1.dll bz2.dll)
            endif()
            foreach(companion_name IN LISTS copy_runtime_companion_names zlib_and_bzip2)
                set(companion_dll "${runtime_dir}/${companion_name}")
                if(EXISTS "${companion_dll}")
                    list(APPEND copy_runtime_dlls_extra "${companion_dll}")
                endif()
            endforeach()
        endforeach()
        if(copy_runtime_dlls_extra)
            list(REMOVE_DUPLICATES copy_runtime_dlls_extra)
        endif()
        set(${out_var} "${copy_runtime_dlls_extra}" PARENT_SCOPE)
endfunction()

function(featherdoc_copy_runtime_dlls target_name)
    if(WIN32)
        # CLI tests can copy the runtime of the CLI they launch.
        set(runtime_owner "${target_name}")
        if(ARGC GREATER 1)
            set(runtime_owner "${ARGV1}")
        endif()
        set(copy_runtime_dlls_extra_lines "")
        if(CMAKE_CONFIGURATION_TYPES)
            foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
                featherdoc_collect_writer_runtime_dlls(runtime_dlls "${config}")
                if(runtime_dlls)
                    string(APPEND copy_runtime_dlls_extra_lines
                        "$<$<CONFIG:${config}>:list(APPEND FEATHERDOC_COPY_RUNTIME_DLLS_DLLS \"${runtime_dlls}\")\n>")
                endif()
            endforeach()
        else()
            featherdoc_collect_writer_runtime_dlls(runtime_dlls "${CMAKE_BUILD_TYPE}")
            if(runtime_dlls)
                set(copy_runtime_dlls_extra_lines
                    "list(APPEND FEATHERDOC_COPY_RUNTIME_DLLS_DLLS \"${runtime_dlls}\")\n")
            endif()
        endif()

        if(NOT copy_runtime_dlls_extra_lines STREQUAL "")
            # Test targets can acquire links after their helper is called.
            set(links "$<TARGET_PROPERTY:${runtime_owner},LINK_LIBRARIES>")
            set(copy_runtime_dlls_extra_lines
                "if($<IN_LIST:FeatherDoc::Pdf,${links}>)\n${copy_runtime_dlls_extra_lines}endif()\n")
        endif()

        # TARGET_RUNTIME_DLLS and TARGET_FILE_DIR are configuration-dependent
        # with multi-config generators.  Generate one script per configuration
        # so Debug, Release, and the other configurations never compete for the
        # same output path with different content.
        set(copy_runtime_dlls_script
            "${CMAKE_CURRENT_BINARY_DIR}/${target_name}_copy_runtime_dlls_$<CONFIG>.cmake")
        set(copy_runtime_dlls_content [=[
set(FEATHERDOC_COPY_RUNTIME_DLLS_DEST "$<TARGET_FILE_DIR:@TARGET_NAME@>")
set(FEATHERDOC_COPY_RUNTIME_DLLS_DLLS "$<TARGET_RUNTIME_DLLS:@RUNTIME_OWNER@>")
@EXTRA_RUNTIME_DLLS@
include("@COMMON_SCRIPT@")
]=])
        string(REPLACE "@RUNTIME_OWNER@" "${runtime_owner}"
            copy_runtime_dlls_content "${copy_runtime_dlls_content}")
        string(REPLACE "@TARGET_NAME@" "${target_name}"
            copy_runtime_dlls_content "${copy_runtime_dlls_content}")
        string(REPLACE "@EXTRA_RUNTIME_DLLS@" "${copy_runtime_dlls_extra_lines}"
            copy_runtime_dlls_content "${copy_runtime_dlls_content}")
        string(REPLACE "@COMMON_SCRIPT@" "${FEATHERDOC_COPY_RUNTIME_DLLS_SCRIPT}"
            copy_runtime_dlls_content "${copy_runtime_dlls_content}")
        file(GENERATE
            OUTPUT "${copy_runtime_dlls_script}"
            CONTENT "${copy_runtime_dlls_content}"
        )
        add_custom_command(
            TARGET ${target_name}
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -P "${copy_runtime_dlls_script}"
        )
    endif()
endfunction()

function(featherdoc_get_imported_runtime_file out_var target_name config)
    if(NOT TARGET ${target_name})
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()

    set(runtime_property_names
        IMPORTED_LOCATION_RELEASE
        IMPORTED_LOCATION_RELWITHDEBINFO
        IMPORTED_LOCATION_MINSIZEREL
        IMPORTED_LOCATION_DEBUG
        IMPORTED_LOCATION_NOCONFIG
        IMPORTED_LOCATION
        IMPORTED_IMPLIB_RELEASE
        IMPORTED_IMPLIB_RELWITHDEBINFO
        IMPORTED_IMPLIB_MINSIZEREL
        IMPORTED_IMPLIB_DEBUG
        IMPORTED_IMPLIB_NOCONFIG
        IMPORTED_IMPLIB)
    string(TOUPPER "${config}" config_upper)
    if(config_upper STREQUAL "DEBUG")
        set(runtime_property_names
            IMPORTED_LOCATION_DEBUG
            IMPORTED_IMPLIB_DEBUG
            IMPORTED_LOCATION_RELEASE
            IMPORTED_LOCATION_RELWITHDEBINFO
            IMPORTED_LOCATION_MINSIZEREL
            IMPORTED_LOCATION_NOCONFIG
            IMPORTED_LOCATION
            IMPORTED_IMPLIB_RELEASE
            IMPORTED_IMPLIB_RELWITHDEBINFO
            IMPORTED_IMPLIB_MINSIZEREL
            IMPORTED_IMPLIB_NOCONFIG
            IMPORTED_IMPLIB)
    endif()

    set(runtime_location "")
    foreach(property_name IN LISTS runtime_property_names)
        if(runtime_location STREQUAL "")
            get_target_property(runtime_location ${target_name} ${property_name})
            if(runtime_location STREQUAL "runtime_location-NOTFOUND")
                set(runtime_location "")
            endif()
        endif()
    endforeach()

    if(runtime_location STREQUAL "")
        if(target_name STREQUAL "PNG::PNG")
            set(runtime_variable_names PNG_LIBRARY_RELEASE PNG_LIBRARY_DEBUG PNG_LIBRARY)
            if(config_upper STREQUAL "DEBUG")
                set(runtime_variable_names PNG_LIBRARY_DEBUG PNG_LIBRARY_RELEASE PNG_LIBRARY)
            endif()
            foreach(variable_name IN LISTS runtime_variable_names)
                if(runtime_location STREQUAL "" AND DEFINED ${variable_name})
                    set(runtime_location "${${variable_name}}")
                    if(runtime_location MATCHES "-NOTFOUND$")
                        set(runtime_location "")
                    endif()
                endif()
            endforeach()
        elseif(target_name STREQUAL "Freetype::Freetype")
            set(runtime_variable_names
                FREETYPE_LIBRARY_RELEASE
                FREETYPE_LIBRARY_DEBUG
                FEATHERDOC_FREETYPE_LIBRARY_RELEASE
                FEATHERDOC_FREETYPE_LIBRARY_DEBUG
                FREETYPE_LIBRARY)
            if(config_upper STREQUAL "DEBUG")
                set(runtime_variable_names
                    FREETYPE_LIBRARY_DEBUG
                    FEATHERDOC_FREETYPE_LIBRARY_DEBUG
                    FREETYPE_LIBRARY_RELEASE
                    FEATHERDOC_FREETYPE_LIBRARY_RELEASE
                    FREETYPE_LIBRARY)
            endif()
            foreach(variable_name IN LISTS runtime_variable_names)
                if(runtime_location STREQUAL "" AND DEFINED ${variable_name})
                    set(runtime_location "${${variable_name}}")
                    if(runtime_location MATCHES "-NOTFOUND$")
                        set(runtime_location "")
                    endif()
                endif()
            endforeach()
        elseif(target_name STREQUAL "harfbuzz::harfbuzz-subset")
            set(runtime_variable_names
                HARFBUZZ_SUBSET_LIBRARY_RELEASE
                HARFBUZZ_SUBSET_LIBRARY_DEBUG
                HARFBUZZ_SUBSET_LIBRARY)
            if(config_upper STREQUAL "DEBUG")
                set(runtime_variable_names
                    HARFBUZZ_SUBSET_LIBRARY_DEBUG
                    HARFBUZZ_SUBSET_LIBRARY_RELEASE
                    HARFBUZZ_SUBSET_LIBRARY)
            endif()
            foreach(variable_name IN LISTS runtime_variable_names)
                if(runtime_location STREQUAL "" AND DEFINED ${variable_name})
                    set(runtime_location "${${variable_name}}")
                    if(runtime_location MATCHES "-NOTFOUND$")
                        set(runtime_location "")
                    endif()
                endif()
            endforeach()
        elseif(target_name STREQUAL "harfbuzz::harfbuzz")
            set(runtime_variable_names
                HARFBUZZ_LIBRARY_RELEASE
                HARFBUZZ_LIBRARY_DEBUG
                HARFBUZZ_LIBRARY)
            if(config_upper STREQUAL "DEBUG")
                set(runtime_variable_names
                    HARFBUZZ_LIBRARY_DEBUG
                    HARFBUZZ_LIBRARY_RELEASE
                    HARFBUZZ_LIBRARY)
            endif()
            foreach(variable_name IN LISTS runtime_variable_names)
                if(runtime_location STREQUAL "" AND DEFINED ${variable_name})
                    set(runtime_location "${${variable_name}}")
                    if(runtime_location MATCHES "-NOTFOUND$")
                        set(runtime_location "")
                    endif()
                endif()
            endforeach()
        endif()
    endif()

    if(runtime_location STREQUAL "")
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()

    get_filename_component(runtime_ext "${runtime_location}" EXT)
    if(runtime_ext STREQUAL ".lib")
        string(REPLACE "/lib/" "/bin/" runtime_location "${runtime_location}")
        string(REPLACE "\\lib\\" "\\bin\\" runtime_location "${runtime_location}")
        string(REGEX REPLACE "\\.lib$" ".dll" runtime_location
            "${runtime_location}")
    endif()

    if(NOT EXISTS "${runtime_location}")
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()

    get_filename_component(runtime_ext "${runtime_location}" EXT)
    if(NOT runtime_ext STREQUAL ".dll")
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()

    set(${out_var} "${runtime_location}" PARENT_SCOPE)
endfunction()

function(featherdoc_pdf_runtime_environment_for_config out_var include_pdfium_dir config)
    set(runtime_dirs)

    featherdoc_writer_runtime_targets(writer_targets)
    foreach(runtime_target IN LISTS writer_targets)
        featherdoc_get_imported_runtime_file(runtime_dll "${runtime_target}" "${config}")
        if(NOT runtime_dll STREQUAL "")
            get_filename_component(runtime_dir "${runtime_dll}" DIRECTORY)
            list(APPEND runtime_dirs "${runtime_dir}")
        endif()
    endforeach()

    if(include_pdfium_dir AND FEATHERDOC_BUILD_PDF_IMPORT AND
       DEFINED FEATHERDOC_RESOLVED_PDFIUM_OUT_DIR AND
       NOT "${FEATHERDOC_RESOLVED_PDFIUM_OUT_DIR}" STREQUAL "")
        list(APPEND runtime_dirs "${FEATHERDOC_RESOLVED_PDFIUM_OUT_DIR}")
    endif()

    list(REMOVE_DUPLICATES runtime_dirs)
    if(runtime_dirs)
        if(WIN32)
            list(JOIN runtime_dirs ";" runtime_path)
            string(REPLACE ";" "\\;" runtime_path "${runtime_path};$ENV{PATH}")
        else()
            list(JOIN runtime_dirs ":" runtime_path)
            string(APPEND runtime_path ":$ENV{PATH}")
        endif()
        set(${out_var} "PATH=${runtime_path}" PARENT_SCOPE)
    else()
        set(${out_var} "" PARENT_SCOPE)
    endif()
endfunction()

function(featherdoc_collect_pdf_runtime_environment out_var include_pdfium_dir)
    if(CMAKE_CONFIGURATION_TYPES)
        set(environment "")
        foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
            featherdoc_pdf_runtime_environment_for_config(value "${include_pdfium_dir}" "${config}")
            if(NOT value STREQUAL "")
                string(APPEND environment "$<$<CONFIG:${config}>:${value}>")
            endif()
        endforeach()
    else()
        featherdoc_pdf_runtime_environment_for_config(environment
            "${include_pdfium_dir}" "${CMAKE_BUILD_TYPE}")
    endif()
    set(${out_var} "${environment}" PARENT_SCOPE)
endfunction()
