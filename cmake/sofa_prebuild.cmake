
file(WRITE ${ASSIST_BUILD}/prebuild/lib/plugin_list.conf.default)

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
    set(ASSIST_ADD_DIRECTORY "sofa_plugin_export_package")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()

macro(add_sofa_plugin)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "sofa_plugin_export_package")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()
