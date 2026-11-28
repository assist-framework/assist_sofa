#assist_ignore_directory("*runSofa*")

file(GLOB SOFA_FILES  "${CMAKE_BINARY_DIR}/lib/cmake/*.cmake")
if (NOT "${SOFA_FILES}" STREQUAL "")
    file(REMOVE ${SOFA_FILES})
endif()

set(Sofa_VERSION 1 CACHE INTERNAL "")

# SOFA assigns IDE FOLDER properties such as "libraries", "applications" and
# "Sofa.Component".  In an embedded build Qt Creator shows these beside the
# ASSIST source directories, even though their sources live below assist/.
# Reparent only the vendor targets after the top-level CMakeLists has finished:
# SOFA sets some of these properties near the end of its own configure pass,
# and SofaPython3 is added later by the ASSIST superproject.
function(assist_group_embedded_sofa_ide_targets)
    get_property(_assist_sofa_targets GLOBAL PROPERTY ASSIST_BUILD_TARGET)
    get_property(_assist_sofa_root GLOBAL PROPERTY ASSIST_EMBEDDED_SOFA_ROOT)
    if(NOT _assist_sofa_root)
        set(_assist_sofa_root
            "${CMAKE_SOURCE_DIR}/assist/simulation/assist_sofa/sofa")
    endif()
    if(NOT EXISTS "${_assist_sofa_root}")
        return()
    endif()

    file(REAL_PATH "${_assist_sofa_root}" _assist_sofa_root_real)
    set(_assist_sofapython_root
        "${CMAKE_SOURCE_DIR}/assist/simulation/assist_sofapython/SofaPython3")
    if(EXISTS "${_assist_sofapython_root}")
        file(REAL_PATH "${_assist_sofapython_root}" _assist_sofapython_root_real)
    endif()

    set(_assist_grouped 0)
    foreach(_assist_target IN LISTS _assist_sofa_targets)
        if(NOT TARGET "${_assist_target}")
            continue()
        endif()
        get_target_property(_assist_folder "${_assist_target}" FOLDER)
        if(NOT _assist_folder OR _assist_folder MATCHES "^sofa(/|$)")
            continue()
        endif()
        get_target_property(_assist_source "${_assist_target}" SOURCE_DIR)
        if(NOT _assist_source OR NOT EXISTS "${_assist_source}")
            continue()
        endif()
        file(REAL_PATH "${_assist_source}" _assist_source_real)

        set(_assist_vendor_target FALSE)
        foreach(_assist_vendor_root IN ITEMS
                "${_assist_sofa_root_real}" "${_assist_sofapython_root_real}")
            if(_assist_vendor_root)
                string(FIND "${_assist_source_real}/" "${_assist_vendor_root}/"
                    _assist_prefix_position)
                if(_assist_prefix_position EQUAL 0)
                    set(_assist_vendor_target TRUE)
                    break()
                endif()
            endif()
        endforeach()
        if(_assist_vendor_target)
            set_property(TARGET "${_assist_target}" PROPERTY FOLDER
                "sofa/${_assist_folder}")
            math(EXPR _assist_grouped "${_assist_grouped} + 1")
        endif()
    endforeach()
    message(STATUS "ASSIST: grouped ${_assist_grouped} embedded SOFA IDE targets under sofa/")
endfunction()

# SOFA's install macros intentionally key relocatable paths on
# CMAKE_PROJECT_NAME.  When SOFA is embedded in ASSIST, CMAKE_PROJECT_NAME is
# the top-level ASSIST project rather than "Sofa", so the upstream macros look
# for ASSIST_*_RELOCATABLE_PATH and otherwise emit a warning even for the valid
# RELOCATABLE value "plugins".  Provide only those top-level aliases; no SOFA
# source file needs to be patched.
if(CMAKE_PROJECT_NAME)
    foreach(_assist_sofa_relocatable_type applications plugins projects)
        string(TOUPPER
            "${CMAKE_PROJECT_NAME}_${_assist_sofa_relocatable_type}_RELOCATABLE_PATH"
            _assist_sofa_relocatable_var)
        set(${_assist_sofa_relocatable_var}
            "${_assist_sofa_relocatable_type}"
            CACHE INTERNAL
            "SOFA relocatable path alias for the embedded ASSIST build"
            FORCE)
    endforeach()
    unset(_assist_sofa_relocatable_type)
    unset(_assist_sofa_relocatable_var)
endif()

#set(SOFA_ALLOW_FETCH_DEPENDENCIES ON CACHE INTERNAL "")
# list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)
# list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)

set(metis_FIND_VERSION_EXACT FALSE)

# SOFA's SofaCUDA.Component is created in a nested add_subdirectory().
# ASSIST intentionally clears sofa_plugin_callback for those nested targets,
# so a definition placed only in sofa_plugin_callback is never applied.
# Registered target options also run from assist_activate_default(), which is
# the activation path used by SofaCUDA.Component.
function(assist_sofacuda_visual_target_options TARGET_NAME)
    if("${TARGET_NAME}" STREQUAL "SofaCUDA.Component")
        # Without this, CudaVisualModel::internalDraw is compiled as a no-op.
        target_compile_definitions(${TARGET_NAME} PRIVATE SOFACUDA_HAVE_SOFA_GL=1)
        message(STATUS "ASSIST: enabled SOFACUDA_HAVE_SOFA_GL=1 for ${TARGET_NAME}")
    endif()
endfunction()
assist_register_target_options_callback(assist_sofacuda_visual_target_options)

# SofaAsyncSolvers uses legacy API macros and its public header historically
# shares an include guard with SofaSolvers.  Supply the producer/consumer API
# contract from the integration layer so the external sources remain untouched.
function(assist_sofa_legacy_solver_api_options TARGET_NAME)
    if("${TARGET_NAME}" STREQUAL "SofaAsyncSolvers")
        target_compile_definitions(${TARGET_NAME} PRIVATE
            SOFA_BUILD_ASYNC_SOLVERS
            SOFA_ASYNC_SOLVERS_API=SOFA_EXPORT_DYNAMIC_LIBRARY
            SOFA_SOLVERS_API=SOFA_IMPORT_DYNAMIC_LIBRARY)
        target_compile_definitions(${TARGET_NAME} INTERFACE
            SOFA_ASYNC_SOLVERS_API=SOFA_IMPORT_DYNAMIC_LIBRARY
            SOFA_SOLVERS_API=SOFA_IMPORT_DYNAMIC_LIBRARY)
    endif()
endfunction()
assist_register_target_options_callback(assist_sofa_legacy_solver_api_options)


macro(sofa_hide_static_spdlog TARGET_NAME)
    if(UNIX AND NOT APPLE AND TARGET ${TARGET_NAME})
        get_target_property(_assist_sofa_target_type ${TARGET_NAME} TYPE)
        if(_assist_sofa_target_type STREQUAL "SHARED_LIBRARY"
           OR _assist_sofa_target_type STREQUAL "MODULE_LIBRARY"
           OR _assist_sofa_target_type STREQUAL "EXECUTABLE")
            target_link_options(${TARGET_NAME} PRIVATE
                "-Wl,--exclude-libs,libspdlog.a"
            )
        endif()
    endif()
endmacro()


macro(sofa_framework_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)
    
    assist_target_link_library(${TARGET_NAME})
    sofa_hide_static_spdlog(${TARGET_NAME})

    if (EXISTS "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    endif()

    ##DISABLE WARNINGS IN SOFA
    # CMake >= 3.25 can mark a target's exported include directories as system
    # for consumers without copying/re-injecting generator-expression properties.
    # This suppresses diagnostics originating inside embedded upstream SOFA headers
    # while preserving warnings at Assist/user-plugin call sites.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.25")
        set_property(TARGET ${TARGET_NAME} PROPERTY SYSTEM TRUE)
    endif()

    get_target_property(_target_type ${TARGET_NAME} TYPE)
    # Interface libraries have no translation units of their own.  Do not
    # propagate -w to consumers: SYSTEM include propagation is sufficient.
    if(NOT _target_type STREQUAL "INTERFACE_LIBRARY")
        target_compile_options(${TARGET_NAME} PRIVATE -w)
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${TARGET_NAME} PRIVATE -fno-var-tracking-assignments)
        endif()
    endif()

    assist_make_export_install(${TARGET_NAME})

    assist_set_target_output_directories(${TARGET_NAME})

endmacro()

macro(sofa_plugin_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)

    # Everything added through add_sofa_plugin() is an externally maintained
    # compatibility module. Keep Assist warnings strict without imposing them
    # on those sources.
    assist_mark_target_external(${TARGET_NAME})
    assist_configure_target(${TARGET_NAME})

    get_target_property(_type ${TARGET_NAME} TYPE)

    # Only the plugins physically belonging to the embedded upstream SOFA tree
    # are vendor code. Historical/user-controlled plugins under project/sofa
    # must keep the normal Assist warning policy.
    get_target_property(_assist_sofa_plugin_source_dir ${TARGET_NAME} SOURCE_DIR)
    get_property(_assist_sofa_root GLOBAL PROPERTY ASSIST_EMBEDDED_SOFA_ROOT)
    set(_assist_sofa_upstream_plugin FALSE)
    if(_assist_sofa_plugin_source_dir AND _assist_sofa_root)
        file(REAL_PATH "${_assist_sofa_root}" _assist_sofa_root_real)
        file(REAL_PATH "${_assist_sofa_plugin_source_dir}" _assist_sofa_plugin_source_real)

        # This callback is deferred until Assist activates the target. Avoid
        # cmake_path(IS_PREFIX) here: its path-var contract is fragile when the
        # root is supplied through deferred/global-property state. Compare the
        # normalized real paths instead, with a trailing slash to reject sibling
        # directories such as ".../sofa-old".
        string(FIND
            "${_assist_sofa_plugin_source_real}/"
            "${_assist_sofa_root_real}/"
            _assist_sofa_prefix_pos)
        if(_assist_sofa_prefix_pos EQUAL 0)
            set(_assist_sofa_upstream_plugin TRUE)
        endif()
    endif()

    if(_assist_sofa_upstream_plugin)
        if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.25")
            set_property(TARGET ${TARGET_NAME} PROPERTY SYSTEM TRUE)
        endif()
        if(NOT _type STREQUAL "INTERFACE_LIBRARY")
            target_compile_options(${TARGET_NAME} PRIVATE -w)
            if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
                target_compile_options(${TARGET_NAME} PRIVATE -fno-var-tracking-assignments)
            endif()
        endif()
    endif()

    assist_target_link_library(${TARGET_NAME})
    sofa_hide_static_spdlog(${TARGET_NAME})

    #Generate a plugin file
    assist_generate_plugin(${TARGET_NAME})

    assist_find_global_property(ASSIST_AUTOLOAD "${TARGET_NAME}" IDX_AUTOLOAD)
    if (NOT IDX_AUTOLOAD EQUAL -1)
        assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
        file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "${TARGET_NAME}:${INTERNAL_LINK}\n")
    endif()

    ##MOVE Config file generated by sofa in the assist dir
    if (EXISTS "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    endif()

    assist_make_export_install(${TARGET_NAME})
    assist_set_target_output_directories(${TARGET_NAME} PLUGIN)

endmacro()

function(add_sofa)
    get_plugin_path(${ARGV0} PLUGIN_PATH)

    if(EXISTS ${PLUGIN_PATH})
        # The embedded SOFA root is the directory that was actually resolved by
        # add_sofa(), not a path reconstructed from the include context of this
        # helper. Keep it visible while configuring SOFA and persist the exact
        # resolved root for deferred plugin callbacks.
        set(SOFA_ROOT "${PLUGIN_PATH}")
        set(SOFA_ROOT "${PLUGIN_PATH}" PARENT_SCOPE)
        set_property(GLOBAL PROPERTY ASSIST_EMBEDDED_SOFA_ROOT "${PLUGIN_PATH}")

        set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
        set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
        set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
        assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_framework_callback")
        assist_add_subdirectory(${ARGN})
        assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")

        if(WIN32 AND TARGET Sofa.Simulation.Common AND TinyXML2_DLL)
            # WinDepPack keeps the runtime next to its import library.
            # Otherwise use the DLL found by SOFA.
            set(_tinyxml2_runtime "${TinyXML2_DLL}")
            get_filename_component(_tinyxml2_library_dir "${TinyXML2_LIBRARY}" DIRECTORY)
            if(_tinyxml2_library_dir AND EXISTS "${_tinyxml2_library_dir}/tinyxml2.dll")
                set(_tinyxml2_runtime "${_tinyxml2_library_dir}/tinyxml2.dll")
            endif()
            file(COPY "${_tinyxml2_runtime}" DESTINATION "${ASSIST_INSTALL_LIBS}")
        endif()
    endif()
endfunction()




function(add_sofa_plugin)
    get_plugin_path(${ARGV0} _assist_external_plugin_path)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_get_global_property(ASSIST_EXTERNAL_TARGET_CONTEXT)
    set(_assist_old_external_context "${ASSIST_EXTERNAL_TARGET_CONTEXT}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_plugin_callback")
    assist_set_global_property(ASSIST_EXTERNAL_TARGET_CONTEXT TRUE)
    assist_add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
    assist_set_global_property(ASSIST_EXTERNAL_TARGET_CONTEXT "${_assist_old_external_context}")
    assist_mark_directory_targets_external("${_assist_external_plugin_path}")
endfunction()

macro(install_sofa_macros)
    if (EXISTS ${CMAKE_BINARY_DIR}/lib/cmake/SofaMacros.cmake)
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/SofaMacros.cmake" "${CMAKE_BINARY_DIR}/lib/assist/SofaMacros.cmake")
    endif()

    if (EXISTS ${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosConfigure.cmake)
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosConfigure.cmake" "${CMAKE_BINARY_DIR}/lib/assist/SofaMacrosConfigure.cmake")
    endif()

    if (EXISTS ${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosInstall.cmake)
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosInstall.cmake" "${CMAKE_BINARY_DIR}/lib/assist/SofaMacrosInstall.cmake")
    endif()

    if (EXISTS ${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosPython.cmake)
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosPython.cmake" "${CMAKE_BINARY_DIR}/lib/assist/SofaMacrosPython.cmake")
    endif()

    if (EXISTS ${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosUtils.cmake)
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/SofaMacrosUtils.cmake" "${CMAKE_BINARY_DIR}/lib/assist/SofaMacrosUtils.cmake")
    endif()

    if (EXISTS ${CMAKE_BINARY_DIR}/lib/cmake/CMakeParseLibraryList.cmake)
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/CMakeParseLibraryList.cmake" "${CMAKE_BINARY_DIR}/lib/assist/CMakeParseLibraryList.cmake")
    endif()
endmacro()

# Run Colcon at end
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL install_sofa_macros)
