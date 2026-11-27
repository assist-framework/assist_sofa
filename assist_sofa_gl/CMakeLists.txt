cmake_minimum_required(VERSION 3.10)
project(assist_sofa_gl)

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

find_package(assist_core REQUIRED)
find_package(assist_gl REQUIRED)
find_package(assist_sofa REQUIRED)
find_package(assist_ast REQUIRED)

find_package(Sofa.GL REQUIRED)
find_package(Sofa.GL.Component.Rendering3D REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(${PROJECT_NAME}
    assist_core assist_gl assist_sofa assist_ast
    Sofa.GL
    Sofa.GL.Component.Rendering3D
)

assist_create_plugin(${PROJECT_NAME}
    persistence [[silent]]
    auto-load [[
assist_gl
assist_sofa
]])
            
