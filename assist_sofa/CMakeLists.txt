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
list(APPEND SOURCE_FILES "src/assist/sofaplugin/SofaExternalViewer.cpp")
list(APPEND SOURCE_FILES "src/assist/sofaplugin/AssistSceneControls.cpp")
list(APPEND SOURCE_FILES "src/assist/sofaplugin/AssistIndexFileLoader.cpp")
list(REMOVE_DUPLICATES SOURCE_FILES)

file(GLOB_RECURSE SCENES_FILES
    "scenes/*.flow"
    "scenes/*.py"
    "scenes/*.flow.view"
    "scenes/*.scn"
)

find_package(Eigen3 REQUIRED )
include_directories(${EIGEN3_INCLUDE_DIR})

find_package(assist_core REQUIRED)
find_package(assist_image REQUIRED)
find_package(Sofa.Framework REQUIRED)
find_package(Sofa.Simulation.Core REQUIRED)
find_package(Sofa.Component.StateContainer REQUIRED)
find_package(Sofa.Component.Constraint.Lagrangian REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${SCENES_FILES})
set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_SOURCE_DIR=\"${SOFA_SOURCE_DIR}\" ")

target_link_libraries(${PROJECT_NAME}
    Sofa.Framework
    Sofa.Simulation.Core
    Sofa.Component.StateContainer
    Sofa.Component.Constraint.Lagrangian
    assist_core
    assist_image
)

assist_create_plugin(${PROJECT_NAME}
    description [[SOFA simulation bridge and component integration for Assist]]
    icon [[
rect-filled 32 64 480 448 darkgray
rect 32 64 480 448 8 lightgray
line 134 246 82 190 16 orange
line 134 246 142 142 14 orange
line 134 246 214 200 12 orange
line 134 246 105 334 14 orange
line 134 246 217 303 12 orange
circle-filled 134 246 35 orange
circle-filled 82 190 22 orange
circle-filled 142 142 20 orange
circle-filled 214 200 12 orange
circle-filled 105 334 20 orange
circle-filled 217 303 11 orange
text 328 256 106 lightgray SOFA
]])
