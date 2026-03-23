cmake_minimum_required(VERSION 3.5)
project(assist_sofa)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic -Wno-deprecated -Wno-deprecated-declarations)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)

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


find_package(Eigen3 REQUIRED )
include_directories(${EIGEN3_INCLUDE_DIR})

find_package(assist_core REQUIRED)
find_package(Sofa.Framework REQUIRED)
find_package(Sofa.Simulation.Core REQUIRED)
#find_package(Sofa.Component.LinearSystem REQUIRED)
#find_package(Sofa.Component.LinearSolver REQUIRED)
#find_package(Sofa.Component.LinearSolver.Iterative REQUIRED)
#find_package(Sofa.Component.Mass REQUIRED)
#find_package(Sofa.Helper REQUIRED)
#find_package(Sofa.Core REQUIRED)
#find_package(Sofa.Simulation.Graph REQUIRED)
#find_package(Sofa.Simulation.Common REQUIRED)
#find_package(Sofa.Component.Constraint.Lagrangian REQUIRED)
find_package(Sofa.Component.StateContainer REQUIRED)
#find_package(Sofa.Component.Topology.Container.Grid REQUIRED)
#find_package(Sofa.Component.Topology.Mapping REQUIRED)
#find_package(Sofa.Component.AnimationLoop REQUIRED)
#find_package(Sofa.Component.SolidMechanics.FEM.Elastic REQUIRED)
#find_package(Sofa.Component.Engine.Select REQUIRED)
#find_package(Sofa.Component.Constraint.Projective REQUIRED)
#find_package(Sofa.Component.Mapping.Linear REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${SCENES_FILES})
set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_PLUGIN_DIR=\"${SOFA_PLUGIN_DIR}\" -DSOFA_SOURCE_DIR=\"${SOFA_SOURCE_DIR}\" ")

target_link_libraries(${PROJECT_NAME}
    Sofa.Framework
    Sofa.Simulation.Core
    Sofa.Component.StateContainer
#    Sofa.Component.LinearSystem
#    Sofa.Component.LinearSolver
#    Sofa.Component.LinearSolver.Direct
#    Sofa.Component.LinearSolver.Iterative
#    Sofa.Component.Mass
#    Sofa.Helper
#    Sofa.Core
#    Sofa.Simulation.Core
#    Sofa.Simulation.Graph
#    Sofa.Simulation.Common
#    Sofa.Component.Constraint.Lagrangian
#    Sofa.Component.StateContainer
#    Sofa.Component.Topology.Container.Grid
#    Sofa.Component.Topology.Mapping
#    Sofa.Component.AnimationLoop
#    Sofa.Component.SolidMechanics.FEM.Elastic
#    Sofa.Component.Engine.Select
#    Sofa.Component.Constraint.Projective
#    Sofa.Component.Mapping.Linear
    assist_core
)

assist_create_plugin(${PROJECT_NAME})
