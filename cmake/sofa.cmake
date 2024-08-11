
######################

#function(export_sofa_target)
#    #if we are on the mimesis branch, this function must be disable since targets are exported by sofa
#    #if you are in master you need to acrivate this function so that assist export targets of sofa

#    install(TARGETS ${ARGV0} EXPORT ${ARGV0})
#    export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake")

#    set_target_properties(${ARGV0} PROPERTIES COMPILE_FLAGS "-DSOFA_TARGET=\"${ARGV0}/\"")
#    set_target_properties(${ARGV0} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS})
#    set_target_properties(${ARGV0} PROPERTIES DEBUG_POSTFIX "")

#    #Disable warnings in sofa
#    target_compile_options(${ARGV0} PRIVATE -w)
#endfunction()

#redefine cmake project() command to set the MAIN_PROJECT_NAME
#macro(project)
#    _project(${ARGN})

#    #capture MAIN_PROJECT_NAME only if not set i.e. only the first project name
#    if ("${MAIN_PROJECT_NAME}" STREQUAL "")
#        set(MAIN_PROJECT_NAME "${PROJECT_NAME}" CACHE INTERNAL "")
##        set(LAST_PROJECT_LIBRARY_PATH "${CMAKE_LIBRARY_PATH}" CACHE INTERNAL "")
#    else()
#        set(SUB_PROJECT_NAME "${PROJECT_NAME};${SUB_PROJECT_NAME}" CACHE INTERNAL "")
#    endif()
#endmacro()

#function(export_sofa_plugin)
#    #if we are on the mimesis branch, this function must be disable since targets are exported by sofa
#    #if you are in master you need to acrivate this function so that assist export targets of sofa

#    if (NOT "${ARGV0}" STREQUAL "")
#        get_target_property(BUILD_TARGET ${ARGV0} INSTALL_RPATH)
#        if (NOT "${BUILD_TARGET}" STREQUAL "BUILD_TARGET-NOTFOUND")
#            if (TARGET ${ARGV0})
#                # Do something when target found
#                install(TARGETS ${ARGV0} EXPORT ${ARGV0})
#                export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake")
#            else()
#              message("TARGET DOES NOT EXIST ${ARGV0}")
#            endif()
#        else()
#          message("WARNING IGNORE EXPORTING TARGET ${ARGV0}")
#        endif()
#    endif()

#endfunction()


macro(sofa_export_package)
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

    #Disable warnings in sofa
    target_compile_options(${ARGV0} PRIVATE -w)
endmacro(sofa_export_package)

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

#macro(link_sofa_plugin)
#    #create a sim link to make the sofa plugin a assist plugin
#    add_custom_target(
#        ${ARGV0}_LINK ALL
#        COMMAND ${CMAKE_COMMAND} -P ${ASSIST_BINARY_DIR}/cmake-generated/create_assist_link.cmake ${ASSIST_INSTALL_LIBS}/lib${ARGV0}.so
#    )

#    add_dependencies(${ARGV0}_LINK ${ARGV0})
#endmacro(link_sofa_plugin)

macro(add_sofa_plugin)
    get_plugin_path(${ARGV0} PLUGIN_PATH BUILD_PLUGIN_PATH)

    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/lib)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/lib)

    #set MAIN_PROJECT_NAME to empty so that we capture only the first project name
#    set(MAIN_PROJECT_NAME "" CACHE INTERNAL "")
#    set(SUB_PROJECT_NAME "" CACHE INTERNAL "")

    set(ASSIST_EXPORT_FUNC "sofa_export_package" CACHE INTERNAL "") ##Function for exporting new package
    add_subdirectory(${PLUGIN_PATH} ${BUILD_PLUGIN_PATH})

#    export_sofa_target(${MAIN_PROJECT_NAME})
#    link_sofa_plugin(${MAIN_PROJECT_NAME})

#    foreach(SOFA_TARGET ${SUB_PROJECT_NAME})
#        export_sofa_target(${SOFA_TARGET})
#    endforeach()
    export_all_new_targets()
endmacro(add_sofa_plugin)

#macro(add_sofa_plugin_no_target)
#    get_plugin_path(${ARGV0} PLUGIN_PATH BUILD_PLUGIN_PATH)

#    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/lib)
#    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/lib)

#    #set MAIN_PROJECT_NAME to empty so that we capture only the first project name
#    set(MAIN_PROJECT_NAME "" CACHE INTERNAL "")
#    set(SUB_PROJECT_NAME "" CACHE INTERNAL "")

#    add_subdirectory(${PLUGIN_PATH} ${BUILD_PLUGIN_PATH})

#    export_sofa_target(${MAIN_PROJECT_NAME})
#    link_sofa_plugin(${MAIN_PROJECT_NAME})
#endmacro(add_sofa_plugin_no_target)


file(GLOB SOFA_FILES  "${CMAKE_BINARY_DIR}/lib/cmake/*.cmake")
if (NOT "${SOFA_FILES}" STREQUAL "")
    file(REMOVE ${SOFA_FILES})
endif()

