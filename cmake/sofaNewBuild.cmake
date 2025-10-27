
set(SOFA_ALLOW_FETCH_DEPENDENCIES ON CACHE INTERNAL "")

macro(sofa_plugin_callback)
    # message("sofa_target_callback ${ARGV0}")

    # install(TARGETS ${ARGV0} EXPORT ${ARGV0})
    # export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake" )
endmacro()

macro(sofa_find_package)
endmacro()

macro(sofa_create_package_with_targets)
endmacro()

macro(add_sofa PATH)
    # list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/cmake")
    # list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)
    # list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)
    set(metis_FIND_VERSION_EXACT FALSE)

    # set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
    # set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

    # file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Compat)
    # file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Component.Compat)

    assist_add_subdirectory(${PATH} "")
endmacro()

macro(add_sofa_plugin PATH)
    assist_add_subdirectory(${PATH} "sofa_plugin_callback")
endmacro()
