#include <assist/sofa/task/SofaSimulationLoader.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaSimulationLoaderClass = core::RegisterObject("SofaSimulationLoader")
.add_task<SofaSimulationLoader>();

}

