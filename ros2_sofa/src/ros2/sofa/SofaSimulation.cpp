#include <ros2/sofa/SofaSimulation.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofa {

int SofaSimulationClass = flow::RegisterObject("SofaSimulation")
.add<SofaSimulation>();

}

