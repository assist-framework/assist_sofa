if(ASSIST_PREBUILD)
    file(WRITE ${ASSIST_BUILD}/prebuild/lib/plugin_list.conf.default)

    macro(sofa_create_package_with_targets)
    endmacro()

    macro(sofa_install_libraries)
    endmacro()

    macro(sofa_add_targets_to_package)
    # message("sofa_add_targets_to_package ${ARGN}")
    endmacro()

    macro(sofa_install_git_infos)
    endmacro()

    macro(sofa_set_01)
    endmacro()

    macro(sofa_find_package)
    endmacro()

    macro(sofa_add_subdirectory)
        if(NOT "${ARGV0}" MATCHES "plugin|application")
            # message("sofa_add_subdirectory : ${ARGN}")
            add_subdirectory(${ARGV1})
        endif()
    endmacro()

    macro(sofa_add_subdirectory_modules)
        # message("sofa_add_subdirectory_modules : ${ARGN}")
        # add_subdirectory(${ARGV1})

        set(MODULES ${ARGN})
        list(REMOVE_ITEM MODULES "${ARGV0}")
        list(REMOVE_ITEM MODULES "DIRECTORIES")

        foreach(DIR IN LISTS MODULES)
            add_subdirectory(${DIR})
        endforeach()

    endmacro()

    macro(sofa_add_external)
        # message("sofa_add_external : ${ARGN}")
        # add_subdirectory(${ARGV1})
    endmacro()

    macro(sofa_fetch_dependency)
        # message("sofa_fetch_dependency : ${ARGN}")
        # add_subdirectory(${ARGV1})
    endmacro()

    macro(sofa_install_targets)
    endmacro()

    macro(add_sofa)
        set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
        set(ASSIST_ADD_DIRECTORY "add_sofa_plugin")
        add_subdirectory(${ARGN})
        set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
    endmacro()

    macro(add_sofa_plugin)
        set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
        set(ASSIST_ADD_DIRECTORY "add_sofa_plugin")
        add_subdirectory(${ARGN})
        set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
    endmacro()

    return()
endif()

######################

macro(main_sofa_export_package)
    #Export target only if all dependencies are present (but only check dependencies that are built in the project)
    set(DO_EXPORT True)
    check_export_dependencies(${ARGV0})

    install(TARGETS ${ARGV0} EXPORT ${ARGV0})
    if (DO_EXPORT)
        export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake" )
    endif()

    set_target_properties(${ARGV0} PROPERTIES COMPILE_FLAGS "-DSOFA_TARGET=\"${ARGV0}/\"")
    set_target_properties(${ARGV0} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS})
    set_target_properties(${ARGV0} PROPERTIES DEBUG_POSTFIX "")
endmacro(main_sofa_export_package)

macro(sofa_export_package)
    get_target_property(TARGET_EXPORT ${ARGV0} INSTALL_RPATH)
    if (NOT "${TARGET_EXPORT}" STREQUAL TARGET_EXPORT-NOTFOUND)
        main_sofa_export_package(${ARGV0} ${ARGV1})
#    else()
#        message("SKIP ${ARGV0}")
    endif()

    #Disable warnings in sofa
    get_target_property(TARGET_TYPE ${ARGV0} TYPE)
    if (${TARGET_TYPE} STREQUAL "SHARED_LIBRARY")
        target_compile_options(${ARGV0} PRIVATE -w)
    endif()

endmacro(sofa_export_package)

macro(sofa_plugin_export_package)
    sofa_export_package(${ARGV0} ${ARGV1})
    assist_create_autoload(${ARGV0} PLUGIN_LINK)
    make_plugin_autoload(${ARGV0})
endmacro(sofa_plugin_export_package)

macro(add_sofa)
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/cmake")

    get_plugin_path(${ARGV0} PLUGIN_PATH BUILD_PLUGIN_PATH)
    list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)
    list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)
    set(metis_FIND_VERSION_EXACT FALSE)

    set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
    set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Compat)
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Component.Compat)

    get_property(PREV_CALLBACK GLOBAL PROPERTY ASSIST_EXPORT_CALLBACK)
    set_property(GLOBAL PROPERTY ASSIST_EXPORT_CALLBACK "sofa_export_package")

    add_subdirectory(${PLUGIN_PATH} ${CMAKE_BINARY_DIR}/sofa)

    set_property(GLOBAL PROPERTY ASSIST_EXPORT_CALLBACK "${PREV_CALLBACK}")
endmacro()

macro(add_sofa_plugin)
    get_property(PREV_CALLBACK GLOBAL PROPERTY ASSIST_EXPORT_CALLBACK)
    set_property(GLOBAL PROPERTY ASSIST_EXPORT_CALLBACK "sofa_plugin_export_package")

    add_subdirectory(${ARGN})

    set_property(GLOBAL PROPERTY ASSIST_EXPORT_CALLBACK "${PREV_CALLBACK}")
endmacro(add_sofa_plugin)

file(GLOB SOFA_FILES  "${CMAKE_BINARY_DIR}/lib/cmake/*.cmake")
if (NOT "${SOFA_FILES}" STREQUAL "")
    file(REMOVE ${SOFA_FILES})
endif()

