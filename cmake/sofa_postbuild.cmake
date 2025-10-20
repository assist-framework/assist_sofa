######################


# function(check_export_dependencies)
#     # get libraries
#     get_target_property(target_type "${ARGV0}" TYPE)
#     if (${target_type} STREQUAL "INTERFACE_LIBRARY")
#         get_target_property(libs "${ARGV0}" INTERFACE_LINK_LIBRARIES)
#     else()
#         get_target_property(libs "${ARGV0}" LINK_LIBRARIES)
#     endif()
#
#     FOREACH(FILE_DEP ${libs})
#         if (TARGET ${FILE_DEP})
#             get_property(ALIAS TARGET ${FILE_DEP} PROPERTY ALIASED_TARGET)
#             if("${ALIAS}" STREQUAL "") # check that it's not an alias
#                 find_package(${FILE_DEP} QUIET)
#
#                 get_property(_DEFINED GLOBAL PROPERTY ${FILE_DEP}_PROJECT SET)
#
#                 if (_DEFINED AND
#                     NOT ${FILE_DEP}_FOUND)
#                     set(DO_EXPORT False PARENT_SCOPE)
#                    message("EXPORT NOT FOUND ${ARGV0} :: ${FILE_DEP}")
#                 endif()
#             endif()
#         endif()
#     ENDFOREACH()
# endfunction(check_export_dependencies)

# macro(main_sofa_export_package)
#     #Export target only if all dependencies are present (but only check dependencies that are built in the project)
#     # check_export_dependencies(${ARGV0})
#
#     install(TARGETS ${ARGV0} EXPORT ${ARGV0})
#
#     export(EXPORT ${ARGV0}
#            FILE "${CMAKE_BINARY_DIR}/cmake-targets/targets/${ARGV0}Targets.cmake" )
#
#     set_target_properties(${ARGV0} PROPERTIES COMPILE_FLAGS "-DSOFA_TARGET=\"${ARGV0}/\"")
#     set_target_properties(${ARGV0} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS})
#     set_target_properties(${ARGV0} PROPERTIES DEBUG_POSTFIX "")
# endmacro(main_sofa_export_package)
#
# macro(sofa_export_package)
#     get_target_property(TARGET_EXPORT ${ARGV0} INSTALL_RPATH)
#     if (NOT "${TARGET_EXPORT}" STREQUAL TARGET_EXPORT-NOTFOUND)
#         main_sofa_export_package(${ARGV0} ${ARGV1})
#     endif()
#
#     #Disable warnings in sofa
#     get_target_property(TARGET_TYPE ${ARGV0} TYPE)
#     if (${TARGET_TYPE} STREQUAL "SHARED_LIBRARY")
#         target_compile_options(${ARGV0} PRIVATE -w)
#     endif()
#
# endmacro(sofa_export_package)

# macro(sofa_plugin_export_package)
#     message("[${ARGV0}]")
#     main_sofa_export_package(${ARGV0})
#     # assist_create_autoload(${ARGV0} PLUGIN_LINK)
#     # make_plugin_autoload(${ARGV0})
# endmacro(sofa_plugin_export_package)


# Set policy CMP0069 to NEW to avoid the error
# if(POLICY CMP0074)
# endif()

# Set policy CMP0069 to NEW to avoid the error
if(POLICY CMP0069)
    cmake_policy(SET CMP0069 NEW)
endif()
# 
# macro(include)
#     if(NOT "${ARGN}" MATCHES "SofaMacrosInstall")
#         _include(${ARGN})
#     endif()
# endmacro()
# 
# macro(sofa_create_package_with_targets)
# endmacro()
# 
# macro(sofa_find_package)
#     set(args ${ARGN})
#     list(REMOVE_ITEM args "BOTH_SCOPES")
#     find_package(${args})
# endmacro()
# 
# macro(sofa_install_libraries)
# endmacro()
# 
# macro(sofa_add_targets_to_package)
# endmacro()
# 
# 
# macro(sofa_install_git_infos)
# endmacro()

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

    add_subdirectory(${PLUGIN_PATH} ${CMAKE_BINARY_DIR}/sofa)
endmacro()

macro(add_sofa_plugin)
    add_subdirectory(${ARGN})
endmacro(add_sofa_plugin)


# macro(include)
#     if(NOT "${ARGN}" MATCHES "SofaMacrosInstall|SofaMacrosConfigure")
#         _include(${ARGN})
#     endif()
# endmacro()

