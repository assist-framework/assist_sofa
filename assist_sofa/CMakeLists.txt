cmake_minimum_required(VERSION 3.10)
project(assist_sofa)

set(CMAKE_CXX_STANDARD 17)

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
find_package(Sofa.Component.StateContainer REQUIRED)
find_package(Sofa.Component.Constraint.Lagrangian REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${SCENES_FILES})
set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_PLUGIN_DIR=\"${SOFA_PLUGIN_DIR}\" -DSOFA_SOURCE_DIR=\"${SOFA_SOURCE_DIR}\" ")

target_link_libraries(${PROJECT_NAME}
    Sofa.Framework
    Sofa.Simulation.Core
    Sofa.Component.StateContainer
    Sofa.Component.Constraint.Lagrangian
    assist_core
)

assist_create_plugin(${PROJECT_NAME}
    description [[SOFA simulation bridge and component integration for Assist]]
    icon [[
rect-filled 48 72 464 440 darkgray
rect 48 72 464 440 10 lightgray
text 256 220 118 lightblue SOFA
line 116 344 396 344 8 gray
circle-filled 116 344 16 cyan
circle-filled 256 344 16 orange
circle-filled 396 344 16 green
]])
