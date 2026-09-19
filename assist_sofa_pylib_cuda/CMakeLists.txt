cmake_minimum_required(VERSION 3.10)
project(assist_sofa_pylib_cuda)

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

find_package(assist_pylib REQUIRED )
find_package(assist_sofa_pylib REQUIRED )
find_package(assist_sofa_cuda REQUIRED )

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_pylib
    assist_sofa_pylib
    assist_sofa_cuda
)

assist_create_autoload(${PROJECT_NAME}
    assist_pylib
    assist_sofa_pylib
    assist_sofa_cuda
)
            
