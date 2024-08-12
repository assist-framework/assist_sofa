
######################

macro(main_sofa_export_package)
    target_get_linked_libraries(${ARGV0}  DEPENDENCIES)
    list(REMOVE_ITEM DEPENDENCIES ${ARGV0}) # Remove the plugin itself

    #Export target only if all dependencies are present (but only check dependencies that are built in the project)
    set(DO_EXPORT True)
    FOREACH(FILE_DEP ${DEPENDENCIES})
        find_package(${FILE_DEP} QUIET)
        if (DEFINED ${FILE_DEP}_TARGET_EXPORTED AND NOT ${FILE_DEP}_FOUND)
            set(DO_EXPORT False)
        endif()
    ENDFOREACH()

    install(TARGETS ${ARGV0} EXPORT ${ARGV0})
    if (DO_EXPORT)
        export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake" )
    endif()

    set_target_properties(${ARGV0} PROPERTIES COMPILE_FLAGS "-DSOFA_TARGET=\"${ARGV0}/\"")
    set_target_properties(${ARGV0} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS})
    set_target_properties(${ARGV0} PROPERTIES DEBUG_POSTFIX "")
endmacro(main_sofa_export_package)

macro(sofa_export_package)
    main_sofa_export_package(${ARGV0})

    #Disable warnings in sofa
    target_compile_options(${ARGV0} PRIVATE -w)
endmacro(sofa_export_package)

macro(sofa_plugin_export_package)
    main_sofa_export_package(${ARGV0})

    if (${TARGET_TYPE} STREQUAL "SHARED_LIBRARY")
        make_plugin_autoload(${ARGV0})
    endif()
endmacro(sofa_plugin_export_package)



macro(add_sofa)
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/cmake")

    get_plugin_path(${ARGV0} PLUGIN_PATH BUILD_PLUGIN_PATH)
    list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)

    set(ASSIST_EXPORT_FUNC "sofa_export_package" CACHE INTERNAL "") ##Function for exporting new package
    set(ASSIST_CREATE_LINK False)
    add_subdirectory(${PLUGIN_PATH} ${CMAKE_BINARY_DIR}/sofa)
    set(ASSIST_CREATE_LINK True)

    set(Sofa.GUI_EXPORT_FUNC "" CACHE INTERNAL "")
    set(cxxopts_EXPORT_FUNC "" CACHE INTERNAL "")

    set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/lib" CACHE INTERNAL "")
    set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Compat)
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Component.Compat)

    set(metis_FIND_VERSION_EXACT FALSE)
    list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)

    export_all_new_targets()
endmacro()

macro(add_sofa_plugin)
    get_plugin_path(${ARGV0} PLUGIN_PATH BUILD_PLUGIN_PATH)
    set(ASSIST_EXPORT_FUNC "sofa_plugin_export_package" CACHE INTERNAL "") ##Function for exporting new package
    add_subdirectory(${PLUGIN_PATH} ${BUILD_PLUGIN_PATH})
    export_all_new_targets()
endmacro(add_sofa_plugin)

file(GLOB SOFA_FILES  "${CMAKE_BINARY_DIR}/lib/cmake/*.cmake")
if (NOT "${SOFA_FILES}" STREQUAL "")
    file(REMOVE ${SOFA_FILES})
endif()

