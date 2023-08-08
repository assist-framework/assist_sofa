set(SOFA_INSTALL_DIR "$ENV{SOFA_INSTALL_DIR}" CACHE PATH "Path to install directory")

if ("${SOFA_INSTALL_DIR}" STREQUAL "")
    message("Please specify variable SOFA_INSTALL_DIR in cmake")
else()
    #message("BUILDDIR:${CMAKE_BINARY_DIR}")
    list(APPEND CMAKE_PREFIX_PATH ${SOFA_INSTALL_DIR})

    add_cmake_plugin(simulation/assist_sofa/assist_sofa)
    add_cmake_plugin(simulation/assist_sofa/assist_sofa_registrationcst)
    add_cmake_plugin(simulation/assist_sofa/assist_sofa_widget)
    add_cmake_plugin(simulation/assist_sofa/assist_sofa_gl)
endif()
