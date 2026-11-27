cmake_minimum_required(VERSION 3.10)
project(assist_sofa_imgui)

set(CMAKE_CXX_STANDARD 17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    add_compile_options(-Wno-deprecated -Wno-deprecated-declarations)
endif()

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
        "src/*.h"
        "src/*.inl"
        )

file(GLOB_RECURSE SOURCE_FILES
        "src/*.cpp"
        )

find_package(assist_core REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_sofa REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core assist_imgui assist_sofa)
set_target_properties(${PROJECT_NAME} PROPERTIES LINKER_LANGUAGE CXX)

assist_create_plugin(${PROJECT_NAME}
    persistence [[silent]]
    auto-load [[
assist_imgui
assist_sofa
]])
            
