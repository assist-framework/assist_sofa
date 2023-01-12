#include <ros2/sofaplugin/task/SofaSimulationLoader.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int SofaSimulationLoaderClass = flow::RegisterObject("SofaSimulationLoader")
.add<SofaSimulationLoader>();

}

