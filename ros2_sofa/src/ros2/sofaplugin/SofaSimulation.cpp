#include <ros2/sofaplugin/SofaSimulation.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int SofaSimulationClass = flow::RegisterObject("SofaSimulation")
.add<SofaSimulation>();

}

