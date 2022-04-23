#include <ros2/sofaplugin/SofaSimulation.h>
#include <ros2/flow/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <SofaSimulationGraph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <SofaBase/initSofaBase.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace ros2::sofaplugin {

int SofaSimulationClass = flow::RegisterObject("SofaSimulation")
.add<SofaSimulation>();


static int initSimulation() {
    sofa::simulation::graph::init();
    sofa::component::initSofaBase();

    sofa::helper::BackTrace::autodump();

    if (sofa::simulation::getSimulation() == NULL)
        sofa::simulation::setSimulation(new sofa::simulation::graph::DAGSimulation());

//    sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();
#ifdef SOFA_BUILD_DIR
    sofa::helper::system::PluginRepository.addFirstPath(std::string(QUOTE(SOFA_BUILD_DIR)));
#endif

    return 0;
}

int inits = initSimulation();

}

