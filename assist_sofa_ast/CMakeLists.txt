cmake_minimum_required(VERSION 3.10)
project(assist_sofa_ast)

set(CMAKE_CXX_STANDARD 20)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_core REQUIRED)
find_package(assist_ast REQUIRED)
find_package(assist_sofa REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(${PROJECT_NAME} assist_core assist_ast assist_sofa)

assist_create_plugin(${PROJECT_NAME}
    "description=SOFA scene AST loader for .scn files"
    "persistence=silent"
    "ast-loader=extension=.scn ast=scene")
assist_create_autoload(${PROJECT_NAME} assist_core assist_ast assist_sofa)
