#include <ros2/sofaplugin/SofaSimulation.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int SofaSimulationClass = flow::RegisterObject("SofaSimulation")
.add<SofaSimulation>();


static int initSimulation() {
    sofa::simulation::graph::init();

    sofa::helper::BackTrace::autodump();

    if (sofa::simulation::getSimulation() == NULL)
        sofa::simulation::setSimulation(new sofa::simulation::graph::DAGSimulation());

//    sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

    return 0;
}

int inits = initSimulation();

}

