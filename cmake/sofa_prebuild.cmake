
file(WRITE ${ASSIST_BUILD}/prebuild/lib/plugin_list.conf.default)
file(MAKE_DIRECTORY ${ASSIST_BUILD}/prebuild/sofa_config)

list(APPEND CMAKE_PREFIX_PATH "${ASSIST_BUILD}/prebuild/sofa_config")

file(GLOB_RECURSE CLEAN_SOFA_PREV_BUILD
    "${ASSIST_BUILD}/prebuild/sofa_config/*Config.cmake"
)

if (NOT "${CLEAN_SOFA_PREV_BUILD}" STREQUAL "")
    file(REMOVE ${CLEAN_SOFA_PREV_BUILD})
endif()


set(Boost_FOUND TRUE)

# Set policy CMP0069 to NEW to avoid the error
if(POLICY CMP0069)
    cmake_policy(SET CMP0069 NEW)
endif()

macro(include)
    if(NOT "${ARGN}" MATCHES "SofaMacrosInstall|SofaMacrosConfigure")
        _include(${ARGN})
    endif()
endmacro()

macro(sofa_create_package_with_targets)
    # message("sofa_create_package_with_targets ${ARGN}")
    file(WRITE "${ASSIST_BUILD}/prebuild/sofa_config/${ARGV1}Config.cmake")
endmacro()

macro(sofa_install_libraries)
# message("sofa_install_libraries ${ARGN}")
endmacro()

macro(sofa_add_targets_to_package)
# message("sofa_add_targets_to_package ${ARGN}")
endmacro()

macro(sofa_install_git_infos)
endmacro()

macro(sofa_set_01)
    # message("sofa_set_01 ${ARGN}")
endmacro()

macro(sofa_find_package)
    set(args ${ARGN})
    list(REMOVE_ITEM args "BOTH_SCOPES")
    find_package(${args})
endmacro()

macro(sofa_add_subdirectory)
    # message("sofa_add_subdirectory ${ARGV3}")
    if("${ARGV0}" MATCHES "plugin")
        if("${ARGV3}" STREQUAL "ON")
            # message("POKSFDPOFKDSPOK : ${ARGN}")
            add_subdirectory(${ARGV1})
        endif()
        # if (${ARGV0}_FOUND)
        #     message("SHOULD ADD !!!! ")
        # #     add_subdirectory(${ARGV1})
        # endif()
    elseif("${ARGV0}" MATCHES "application")
        # message("APPLICATION ${ARGN}")
    else()
        # message("sofa_add_subdirectory : ${ARGN}")
        add_subdirectory(${ARGV1})
    endif()
endmacro()

macro(sofa_add_subdirectory_modules)
    # message("sofa_add_subdirectory_modules : ${ARGN}")
    # add_subdirectory(${ARGV1})
    # message("sofa_add_subdirectory_modules ${ARGN}")
    
    set(MODULES ${ARGN})
    list(REMOVE_ITEM MODULES "${ARGV0}")
    list(REMOVE_ITEM MODULES "DIRECTORIES")

    foreach(DIR IN LISTS MODULES)
        add_subdirectory(${DIR})
    endforeach()
endmacro()

macro(sofa_add_external)
    # message("sofa_add_external ${ARGN}")

    # message("sofa_add_external : ${ARGN}")
    # add_subdirectory(${ARGV1})
endmacro()

macro(sofa_fetch_dependency)
    # message("sofa_fetch_dependency : ${ARGN}")
    # add_subdirectory(${ARGV1})
endmacro()

macro(sofa_install_targets)
# message("sofa_install_targets ${ARGN}")
endmacro()

macro(add_sofa)
    set(OLD_ADD_DIR ${ASSIST_CALLBACK})
    set(ASSIST_CALLBACK "assist_export_package")
    add_subdirectory(${ARGN})
    set(ASSIST_CALLBACK ${OLD_ADD_DIR})
endmacro()

macro(add_sofa_plugin)
    set(OLD_ADD_DIR ${ASSIST_CALLBACK})
    set(ASSIST_CALLBACK "assist_export_package")
    add_subdirectory(${ARGN})
    set(ASSIST_CALLBACK ${OLD_ADD_DIR})
endmacro()
