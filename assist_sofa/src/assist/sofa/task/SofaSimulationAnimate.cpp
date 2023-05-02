#include <assist/sofa/task/SofaSimulationAnimate.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaSimulationAnimateClass = core::RegisterObject("SofaSimulationAnimate")
.add_task<SofaSimulationAnimate>();

}

