cmake_minimum_required(VERSION 3.5)
project(assist_sofa_gl)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic -Wno-deprecated -Wno-deprecated-declarations)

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
find_package(assist_sofa_imgui REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_imgui_gl REQUIRED)

find_package(Sofa.DefaultType REQUIRED)
find_package(Sofa.Helper REQUIRED)
find_package(Sofa.GL REQUIRED)
find_package(Sofa.GL.Component.Rendering3D REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_core assist_gl assist_sofa assist_sofa_imgui assist_imgui assist_imgui_gl
    Sofa.DefaultType
    Sofa.Helper
    Sofa.GL
    Sofa.GL.Component.Rendering3D
)

assist_create_autoload(${PROJECT_NAME}
    assist_gl
    assist_sofa
    assist_imgui
    assist_sofa_imgui
    assist_imgui_gl
)
            
