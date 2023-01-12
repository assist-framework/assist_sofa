#include <ros2/sofaplugin/task/SofaSimulationAnimate.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int SofaSimulationAnimateClass = flow::RegisterObject("SofaSimulationAnimate")
.add<SofaSimulationAnimate>();

}

