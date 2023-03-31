cmake_minimum_required(VERSION 3.5)
project(assist_sofa_gl)

set(SOFA_INSTALL_DIR "$ENV{SOFA_INSTALL_DIR}" CACHE PATH "Path to install directory")

if ("${SOFA_INSTALL_DIR}" STREQUAL "")
    message(FATAL_ERROR "Please specify variable SOFA_INSTALL_DIR in cmake")
endif()


#message("BUILDDIR:${CMAKE_BINARY_DIR}")
list(APPEND CMAKE_PREFIX_PATH ${SOFA_INSTALL_DIR})

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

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

find_package(SofaDefaultType REQUIRED)
find_package(SofaHelper REQUIRED)
find_package(Sofa.GL REQUIRED)


add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_core assist_gl assist_sofa
    SofaDefaultType
    SofaHelper
    Sofa.GL
)

create_package()
