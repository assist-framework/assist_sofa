cmake_minimum_required(VERSION 3.5)
project(assist_sofa_cuda)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)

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

file(GLOB_RECURSE CUDA_SOURCES
    "src/*.cu"
)

find_package(assist_core REQUIRED)
find_package(assist_sofa REQUIRED)
find_package(CUDA REQUIRED)
find_package(SofaCUDA REQUIRED)
find_package(ZLIB REQUIRED)

get_property(SOFA_SOURCE_DIR_ALL TARGET SofaFramework PROPERTY INTERFACE_INCLUDE_DIRECTORIES)
list(GET SOFA_SOURCE_DIR_ALL 0 SOFA_SOURCE_DIR)

cuda_include_directories("${SofaCUDA_SOURCE_DIR}")
cuda_include_directories("${CMAKE_BINARY_DIR}/include")
cuda_include_directories("${CMAKE_CURRENT_SOURCE_DIR}")
cuda_add_library(${PROJECT_NAME} SHARED ${HEADER_FILES} ${SOURCE_FILES} ${CUDA_SOURCES} OPTIONS ${VERBOSE_PTXAS})


#add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${CUDA_SOURCES})
set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_BUILD_DIR=\"${SofaFramework_DIR}/..\" -DSOFA_SOURCE_DIR=\"${SOFA_SOURCE_DIR}\" ")
#set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_FLAGS "-DSOFA_BUILD_DIR=\"/home/tlha/work/build/sofaPluginsBuild\" -DSOFA_SOURCE_DIR=\"/home/tlha/work/github.com/mimesis-inria/sofa\" ")


target_link_libraries(${PROJECT_NAME}
    assist_core
    assist_sofa
    SofaCUDA
    RegistrationConstraint
    ZLIB::ZLIB)

create_package()



