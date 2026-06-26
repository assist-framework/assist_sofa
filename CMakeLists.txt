add_assist_plugin(assist_sofa)
add_assist_plugin(assist_sofa_utils)
add_assist_plugin(assist_sofa_imgui)
add_assist_plugin(assist_sofa_gl)
add_assist_plugin(assist_sofa_imgui_gl)
add_assist_plugin(assist_pylib_sofa)
add_assist_plugin(assist_sofa_node-editor)
add_assist_plugin(assist_xml_sofa)
add_assist_plugin(assist_xml_sofa_gl)
add_assist_plugin(assist_xml_sofa_node-editor)
add_assist_plugin(assist_sofa_sm)

add_assist_plugin(assist_pylib_sofa_sofapython)


if(CMAKE_CUDA_COMPILER)
    add_assist_plugin(assist_sofa_cuda)
    add_assist_plugin(assist_pylib_sofa_cuda)
endif()
