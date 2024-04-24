#include <assist/sofaplugin/SofaSimulationTimer.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaSimulationTimerClass = core::RegisterObject("SofaSimulationTimer")
.add_task<SofaSimulationTimer>();

}

