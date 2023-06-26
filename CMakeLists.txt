add_subdirectory(assist_sofa)

find_package(assist_cv QUIET)
if(assist_cv_FOUND)
    add_subdirectory(assist_sofa_registrationcst)
endif()

find_package(assist_imgui QUIET)
if(assist_imgui_FOUND)
    add_subdirectory(assist_sofa_widget)
endif()

find_package(assist_gl QUIET)
if(assist_gl_FOUND)
    add_subdirectory(assist_sofa_gl)
endif()
