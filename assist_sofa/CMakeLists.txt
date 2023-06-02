cmake_minimum_required(VERSION 3.5)
project(assist_sofa)

set(SOFA_INSTALL_DIR "$ENV{SOFA_INSTALL_DIR}" CACHE PATH "Path to install directory")

if ("${SOFA_INSTALL_DIR}" STREQUAL "")
    message(FATAL_ERROR "Please specify variable SOFA_INSTALL_DIR in cmake")
endif()


#message("BUILDDIR:${CMAKE_BINARY_DIR}")
list(APPEND CMAKE_PREFIX_PATH ${SOFA_INSTALL_DIR})

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)

find_package( Eigen3 REQUIRED )
include_directories(${EIGEN3_INCLUDE_DIR})

find_package( tinyxml REQUIRED )

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)


file(GLOB_RECURSE SCENES_FILES
    "scenes/*.flow"
    "scenes/*.py"
    "scenes/*.flow.view"
    "scenes/*.scn"
)

find_package(Sofa.Component.LinearSystem REQUIRED)
find_package(Sofa.Component.LinearSolver REQUIRED)
find_package(Sofa.Component.LinearSolver.Direct REQUIRED)
find_package(Sofa.Component.LinearSolver.Iterative REQUIRED)
find_package(SofaFramework REQUIRED)
find_package(Sofa.Helper REQUIRED)
find_package(Sofa.Core REQUIRED)
find_package(Sofa.Simulation.Core REQUIRED)
find_package(Sofa.Simulation.Graph REQUIRED)
find_package(Sofa.Simulation.Common REQUIRED)
find_package(Sofa.Component.Constraint.Lagrangian REQUIRED)
find_package(assist_core REQUIRED)


get_property(SOFA_SOURCE_DIR_ALL TARGET SofaFramework PROPERTY INTERFACE_INCLUDE_DIRECTORIES)
list(GET SOFA_SOURCE_DIR_ALL 0 SOFA_SOURCE_DIR)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${SCENES_FILES})
set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_BUILD_DIR=\"${SofaFramework_DIR}/..\" -DSOFA_SOURCE_DIR=\"${SOFA_SOURCE_DIR}\" ")
#set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_BUILD_DIR=\"/home/tlha/work/build/sofaPluginsBuild\" -DSOFA_SOURCE_DIR=\"/home/tlha/work/github.com/mimesis-inria/sofa\" ")


target_link_libraries(${PROJECT_NAME}
    Sofa.Component.LinearSystem
    Sofa.Component.LinearSolver
    Sofa.Component.LinearSolver.Direct
    Sofa.Component.LinearSolver.Iterative
    SofaFramework
    Sofa.Helper
    Sofa.Core
    Sofa.Simulation.Core
    Sofa.Simulation.Graph
    Sofa.Simulation.Common
    Sofa.Component.Constraint.Lagrangian
    assist_core
    tinyxml
        )

create_package()



