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

macro(main_sofa_export_package)
    #Export target only if all dependencies are present (but only check dependencies that are built in the project)
    # check_export_dependencies(${ARGV0})

    install(TARGETS ${ARGV0} EXPORT ${ARGV0})

    export(EXPORT ${ARGV0}
           FILE "${CMAKE_BINARY_DIR}/cmake-targets/targets/${ARGV0}Targets.cmake" )

    set_target_properties(${ARGV0} PROPERTIES COMPILE_FLAGS "-DSOFA_TARGET=\"${ARGV0}/\"")
    set_target_properties(${ARGV0} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS})
    set_target_properties(${ARGV0} PROPERTIES DEBUG_POSTFIX "")
endmacro(main_sofa_export_package)

macro(sofa_export_package)
    get_target_property(TARGET_EXPORT ${ARGV0} INSTALL_RPATH)
    if (NOT "${TARGET_EXPORT}" STREQUAL TARGET_EXPORT-NOTFOUND)
        main_sofa_export_package(${ARGV0} ${ARGV1})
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


# macro(include)
#     if(NOT "${ARGN}" MATCHES "SofaMacrosInstall|SofaMacrosConfigure")
#         _include(${ARGN})
#     endif()
# endmacro()

