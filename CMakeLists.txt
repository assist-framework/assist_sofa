add_subdirectory(ros2_sofa_data)

find_package(ros2_imgui QUIET)
if(ros2_imgui_FOUND)
    add_subdirectory(ros2_sofa_widget)
endif()

find_package(ros2_gl QUIET)
if(ros2_gl_FOUND)
    add_subdirectory(ros2_sofa_gl)
endif()

if (${ros2_sofa_TASK})
    add_subdirectory(ros2_sofa_task)
endif()
