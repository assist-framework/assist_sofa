cmake_minimum_required(VERSION 3.5)
project(assist_pylib_sofa_sofapython)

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
find_package(assist_sofa REQUIRED)
find_package(SofaPython3::Plugin REQUIRED)
find_package(SofaPython3::Bindings.Sofa.Core REQUIRED)


# [FOUND Plugin]                                            /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/Plugin
# [FOUND Bindings.Sofa.Core]                                /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Sofa/src/SofaPython3/Sofa/Core
# [FOUND Bindings.Sofa.Helper]                              /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Sofa/src/SofaPython3/Sofa/Helper
# [FOUND Bindings.Sofa.Simulation]                          /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Sofa/src/SofaPython3/Sofa/Simulation
# [FOUND Bindings.Sofa.Types]                               /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Sofa/src/SofaPython3/Sofa/Types
# [FOUND Bindings.Sofa]                                     /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Sofa
# [FOUND Bindings.SofaRuntime]                              /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/SofaRuntime
# [FOUND Bindings.SofaTypes]                                /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/SofaTypes
# [FOUND Bindings.Modules.SofaBaseTopology]                 /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules/src/SofaPython3/SofaBaseTopology
# [FOUND Bindings.Modules.SofaDeformable]                   /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules/src/SofaPython3/SofaDeformable
# [FOUND Bindings.Modules.SofaLinearSolver]                 /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules/src/SofaPython3/SofaLinearSolver
# [FOUND Bindings.Modules.SofaLinearSystem]                 /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules/src/SofaPython3/SofaLinearSystem
# [FOUND Bindings.Modules.SofaConstraintSolver]             /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules/src/SofaPython3/SofaConstraintSolver
# [FOUND Bindings.Modules.SofaGL]                           /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules/src/SofaPython3/SofaGL
# [FOUND Bindings.Modules]                                  /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/Modules
# [FOUND Bindings.SofaGui]                                  /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/SofaGui
# [FOUND Bindings.SofaExporter]                             /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings/SofaExporter
# [FOUND Bindings]                                          /home/hadrien/travail/Assist-dev/inria/plugins/SofaPython3/bindings

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_pylib
    assist_sofa
    SofaPython3::Plugin
    SofaPython3::Bindings.Sofa.Core
)

assist_create_autoload(${PROJECT_NAME}
    assist_pylib
    assist_sofa
    SofaPython3::Plugin
    SofaPython3::Bindings.Sofa.Core
)
            
