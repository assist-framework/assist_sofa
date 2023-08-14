cmake_minimum_required(VERSION 3.5)
project(assist_pybinding_sofa)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic -Wno-deprecated -Wno-deprecated-declarations)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_pylib REQUIRED )
find_package(assist_sofa REQUIRED )

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_pylib assist_sofa )

set(ASSIST_BINDING_LIBS ${ASSIST_BINDING_LIBS} ${PROJECT_NAME} PARENT_SCOPE)

create_package()
