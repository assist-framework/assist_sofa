cmake_minimum_required(VERSION 3.10)
project(assist_sofa_sm_SofaSolvers)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_sofa REQUIRED)
find_package(assist_shared_memory REQUIRED)
find_package(SofaSolvers REQUIRED)

add_library(${PROJECT_NAME} SHARED ${HEADER_FILES} ${SOURCE_FILES} ${CUDA_SOURCES})

target_link_libraries(${PROJECT_NAME}
    assist_sofa
    SofaSolvers
    assist_shared_memory
)

assist_create_autoload(${PROJECT_NAME}
    assist_sofa
    SofaSolvers
    assist_shared_memory
)
            
