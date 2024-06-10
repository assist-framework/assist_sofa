include (cmake/sofa.cmake)


#YOU MUST HAVE A DIRECTORY NAMED SOFA IN YOUR SEARCH PATH
#YOU CAN ADD AN EXTERNAL SOFA DIRECTORY WITH add_search_path(PATH TO /sofa)
add_sofa(sofa)

add_search_path(${CMAKE_CURRENT_SOURCE_DIR})
add_assist_plugin(assist_sofa)
add_assist_plugin(assist_sofa_registrationcst)
add_assist_plugin(assist_sofa_widget)
add_assist_plugin(assist_sofa_gl)
add_assist_plugin(assist_sofa_cuda)
add_assist_plugin(assist_pylib_sofa)
