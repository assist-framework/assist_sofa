cmake_minimum_required(VERSION 3.5)
project(assist_pylib_blender_sofa)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
        "src/*.h"
        "src/*.inl"
        )

file(GLOB_RECURSE SOURCE_FILES
        "src/*.cpp"
        )

find_package(assist_core REQUIRED)
find_package(assist_pylib_blender REQUIRED)
find_package(assist_sofa REQUIRED)
find_package(Sofa.Framework REQUIRED)
find_package(Sofa.GUI REQUIRED)
find_package(SofaCUDA REQUIRED)

cuda_include_directories("${SofaCUDA_SOURCE_DIR}")
cuda_include_directories("${CMAKE_BINARY_DIR}/include")
cuda_include_directories("${CMAKE_CURRENT_SOURCE_DIR}")
cuda_add_library(${PROJECT_NAME} SHARED ${HEADER_FILES} ${SOURCE_FILES} ${CUDA_SOURCES} OPTIONS ${VERBOSE_PTXAS})

target_link_libraries(${PROJECT_NAME}
    assist_core
    assist_pylib_blender
    assist_sofa
    Sofa.Framework
    SofaCUDA
    Sofa.GUI
)

create_package()
