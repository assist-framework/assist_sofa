assist_ignore_directory("*runSofa*")

file(GLOB SOFA_FILES  "${CMAKE_BINARY_DIR}/lib/cmake/*.cmake")
if (NOT "${SOFA_FILES}" STREQUAL "")
    file(REMOVE ${SOFA_FILES})
endif()

set(SOFA_ALLOW_FETCH_DEPENDENCIES ON CACHE INTERNAL "")
# list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)
# list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)

set(metis_FIND_VERSION_EXACT FALSE)

    # set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
    # set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

    # file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Compat)
    # file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Component.Compat)

# list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/cmake")
# list(APPEND CMAKE_PREFIX_PATH ${CMAKE_BINARY_DIR}/lib/cmake)


macro(sofa_find_package)
endmacro()

macro(sofa_create_package_with_targets)
endmacro()

macro(sofa_framework_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)
    
    assist_target_link_library(${TARGET_NAME})    

    # assist_find_global_property(ASSIST_PLUGINS "${TARGET_NAME}" IDX_PLUGIN)
    # if (NOT IDX_PLUGIN EQUAL -1)
    #     set(TARGET_FILE "$<TARGET_FILE:${TARGET_NAME}>")
    #     set(SYMLINK_FILE "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")

    #     # Définir la custom target
    #     add_custom_target(${TARGET_NAME}_LINK_PLUGIN ALL
    #         COMMAND ${CMAKE_COMMAND} -E create_symlink "${TARGET_FILE}" "${SYMLINK_FILE}"
    #         COMMENT "Creating symbolic link ${SYMLINK_FILE} -> ${TARGET_FILE}"
    #     )
    #     add_dependencies(${TARGET_NAME}_LINK_PLUGIN ${TARGET_NAME})
    # endif()

    # assist_find_global_property(ASSIST_AUTOLOAD "${TARGET_NAME}" IDX_AUTOLOAD)
    # if (NOT IDX_AUTOLOAD EQUAL -1)
    #     assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
    #     file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "${TARGET_NAME}:${INTERNAL_LINK}\n")
    # endif()
     
    if (EXISTS "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    elseif(EXISTS "${CMAKE_BINARY_DIR}/external_directories/fetched/${TARGET_NAME}-build/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/external_directories/fetched/${TARGET_NAME}-build/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    elseif(EXISTS "${CMAKE_BINARY_DIR}/external_directories/fetched/${TARGET_NAME}/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/external_directories/fetched/${TARGET_NAME}/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    endif()
    
    _export(TARGETS ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")

    # _export(EXPORT ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Targets.cmake")
    
    get_target_property(_target_type ${TARGET_NAME} TYPE)
    if(_target_type STREQUAL "INTERFACE_LIBRARY")
        target_compile_options(${TARGET_NAME} INTERFACE -w)
    else()
        target_compile_options(${TARGET_NAME} PRIVATE -w)
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${TARGET_NAME} PRIVATE -fno-var-tracking-assignments)
        endif()
    endif()

    set_target_properties(${TARGET_NAME} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})
endmacro()

macro(sofa_plugin_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)

    get_target_property(_type ${TARGET_NAME} TYPE)

    if(_type STREQUAL "INTERFACE_LIBRARY")
        target_compile_options(${TARGET_NAME} INTERFACE
            -Wno-deprecated-declarations
            -Wno-extra-semi
        )
    else()
        target_compile_options(${TARGET_NAME} PRIVATE
            -Wno-deprecated-declarations
            -Wno-extra-semi
        )
    endif()

    if ("${TARGET_NAME}" STREQUAL "SofaCUDA.Component")
        target_compile_definitions(${TARGET_NAME} PRIVATE SOFACUDA_HAVE_SOFA_GL=1)
        target_compile_options(${TARGET_NAME} PRIVATE -w)
    endif()

    assist_target_link_library(${TARGET_NAME})

    set(TARGET_FILE "$<TARGET_FILE:${TARGET_NAME}>")
    set(SYMLINK_FILE "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")

    # Définir la custom target
    # add_custom_target(${TARGET_NAME}_LINK_PLUGIN ALL
    #     COMMAND ${CMAKE_COMMAND} -E create_symlink "${TARGET_FILE}" "${SYMLINK_FILE}"
    #     COMMENT "Creating symbolic link ${SYMLINK_FILE} -> ${TARGET_FILE}"
    # )
    add_custom_target(${TARGET_NAME}_LINK_PLUGIN ALL
        COMMAND ${CMAKE_COMMAND} -E touch "${SYMLINK_FILE}"
    )
    add_dependencies(${TARGET_NAME}_LINK_PLUGIN ${TARGET_NAME})

    assist_find_global_property(ASSIST_AUTOLOAD "${TARGET_NAME}" IDX_AUTOLOAD)
    if (NOT IDX_AUTOLOAD EQUAL -1)
        assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
        file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "${TARGET_NAME}:${INTERNAL_LINK}\n")
    endif()


    if (EXISTS "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    endif()

    _export(TARGETS ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")

    # _export(EXPORT ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Targets.cmake")

    set_target_properties(${TARGET_NAME} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})
endmacro()

macro(add_sofa)
    get_plugin_path(${ARGV0})
    get_plugin_path(${ARGV0} PLUGIN_PATH)

    if(EXISTS ${PLUGIN_PATH})
        set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
        set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
        set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
        assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_framework_callback")
        assist_add_subdirectory(${ARGN})
        assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
    endif()
endmacro()


macro(sofa_python_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)

    get_target_property(_type ${TARGET_NAME} TYPE)

    if(_type STREQUAL "INTERFACE_LIBRARY")
        target_compile_options(${TARGET_NAME} INTERFACE
            -Wno-deprecated-declarations
            -Wno-extra-semi
        )
    else()
        target_compile_options(${TARGET_NAME} PRIVATE
            -Wno-deprecated-declarations
            -Wno-extra-semi
        )
    endif()

    if ("${TARGET_NAME}" STREQUAL "SofaCUDA.Component")
        target_compile_definitions(${TARGET_NAME} PRIVATE SOFACUDA_HAVE_SOFA_GL=1)
        target_compile_options(${TARGET_NAME} PRIVATE -w)
    endif()

    assist_target_link_library(${TARGET_NAME})

    assist_find_global_property(ASSIST_AUTOLOAD "${TARGET_NAME}" IDX_AUTOLOAD)
    if (NOT IDX_AUTOLOAD EQUAL -1)
        assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
        file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "${TARGET_NAME}:${INTERNAL_LINK}\n")
    endif()


    if (EXISTS "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake")
        file(RENAME "${CMAKE_BINARY_DIR}/lib/cmake/${TARGET_NAME}Config.cmake" "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
    endif()

    _export(TARGETS ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")
endmacro()


macro(add_sofa_plugin)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_plugin_callback")
    assist_add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(add_sofa_python)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_python_callback")
    assist_add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")

    add_custom_target(copy_python3 ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_BINARY_DIR}/lib/python3 ${ASSIST_INSTALL_LIBS}/python3
    )
endmacro()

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
