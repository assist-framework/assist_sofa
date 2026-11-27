
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/sofa.cmake)

setAssistString(OpenGL_GL_PREFERENCE "LEGACY")
setAssistOption(SOFA_BUILD_TESTS OFF)
setAssistOption(LIBRARY_SOFA_TESTING ON)
setAssistOption(SOFA_FETCH_SOFAGLFW OFF)
setAssistOption(SOFA_ALLOW_FETCH_DEPENDENCIES OFF)

option(ASSIST_BUILD_SOFA_APPLICATIONS
    "Build the upstream runSofa applications (including the Qt GUI)"
    OFF)
setAssistOption(APPLICATION_RUNSOFAGLFW ${ASSIST_BUILD_SOFA_APPLICATIONS})
setAssistOption(APPLICATION_RUNSOFA ${ASSIST_BUILD_SOFA_APPLICATIONS})
setAssistOption(SOFA_WITH_OPENGL ON)

add_search_path("${CMAKE_CURRENT_SOURCE_DIR}/sofa/applications/plugins")

add_assist_plugin(Tight-Inclusion)

#Add the sofa-framework
add_sofa(sofa)

add_assist_plugin(assist_sofa)
add_assist_plugin(assist_sofa_utils)
add_assist_plugin(assist_sofa_imgui)
add_assist_plugin(assist_sofa_gl)
add_assist_plugin(assist_sofa_imgui_gl)
add_assist_plugin(assist_sofa_node-editor)
add_assist_plugin(assist_sofa_ast)
add_assist_plugin(assist_sofa_ast_gl)
add_assist_plugin(assist_sofa_ast_node-editor)
add_assist_plugin(assist_sofa_sm)
add_assist_plugin(assist_sofa_pylib)
add_assist_plugin(assist_sofa_pylib_cuda)

