cmake_minimum_required(VERSION 3.10)
project(assist_sofa_node-editor)

set(CMAKE_CXX_STANDARD 17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    add_compile_options(-Wno-deprecated -Wno-deprecated-declarations)
endif()

find_package( Eigen3 REQUIRED )
include_directories(${EIGEN3_INCLUDE_DIR})

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)
list(APPEND SOURCE_FILES "src/assist/sofa/SofaNodeRefGui.cpp")
list(REMOVE_DUPLICATES SOURCE_FILES)

find_package(assist_core REQUIRED)
find_package(assist_sofa REQUIRED)
find_package(assist_sofa_imgui REQUIRED)
find_package(assist_node-editor REQUIRED)


add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_core assist_sofa assist_sofa_imgui assist_node-editor
)

assist_create_plugin(${PROJECT_NAME}
    persistence [[silent]]
    auto-load [[
assist_sofa
assist_sofa_imgui
assist_node-editor
]])
            
