#include <ros2/sofaplugin/SofaSimulation.h>
#include <ros2/flow/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <SofaSimulationGraph/init.h>
#include <sofa/helper/system/FileRepository.h>
//#include <SofaBase/initSofaBase.h>
#include <filesystem>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace ros2::sofaplugin {

int SofaSimulationClass = flow::RegisterObject("SofaSimulation")
.add<SofaSimulation>();


static int initSimulation() {
#ifdef SOFA_BUILD_DIR
    auto lib_path = std::filesystem::canonical(QUOTE(SOFA_BUILD_DIR));
    sofa::helper::system::PluginRepository.addFirstPath(lib_path);
#endif

#ifdef SOFA_SOURCE_DIR
    auto src_path = std::filesystem::canonical(QUOTE(SOFA_SOURCE_DIR));
    sofa::helper::system::DataRepository.addLastPath(src_path);
#endif

    sofa::simulation::graph::init();
//    sofa::component::initSofaBase();

    sofa::helper::BackTrace::autodump();

    if (sofa::simulation::getSimulation() == NULL)
        sofa::simulation::setSimulation(new sofa::simulation::graph::DAGSimulation());


    return 0;
}

int inits = initSimulation();

}

