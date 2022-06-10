cmake_minimum_required(VERSION 3.5)
project(ros2_sofa_qt)

set(SOFA_INSTALL_DIR "$ENV{SOFA_INSTALL_DIR}" CACHE PATH "Path to install directory")

if ("${SOFA_INSTALL_DIR}" STREQUAL "")
    message(FATAL_ERROR "Please specify variable SOFA_INSTALL_DIR in cmake")
endif()

#message("BUILDDIR:${CMAKE_BINARY_DIR}")
list(APPEND CMAKE_PREFIX_PATH ${SOFA_INSTALL_DIR})
list(APPEND CMAKE_PREFIX_PATH ${SOFA_INSTALL_DIR}/../../_deps/cxxopts-build/)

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

set(CMAKE_AUTOMOC ON)
find_package(Qt5 COMPONENTS Core Widgets Gui OpenGL REQUIRED)
find_package(ros2_flow_qt REQUIRED)
find_package(ros2_sofa REQUIRED)
find_package(ros2_sofa_gl REQUIRED)

find_package(Sofa.SimulationCore REQUIRED)
find_package(SofaCore REQUIRED)
find_package(SofaHelper REQUIRED)
find_package(SofaDefaultType REQUIRED)
find_package(SofaGraphComponent REQUIRED)
find_package(SofaBaseMechanics REQUIRED)
find_package(QGLViewer REQUIRED)
find_package(Sofa.GUI.Batch REQUIRED)
find_package(SofaGuiQt REQUIRED)
#find_package(SofaGui REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    ros2_flow_qt ros2_sofa ros2_sofa_gl
    Qt5::Core Qt5::Widgets Qt5::Gui Qt5::OpenGL
    
    Sofa.SimulationCore 
    SofaCore
    SofaHelper
    SofaDefaultType
    SofaGraphComponent
    SofaBaseMechanics
    QGLViewer
    Sofa.GUI.Batch 
    SofaGuiQt
#    SofaGui
)

create_package()
