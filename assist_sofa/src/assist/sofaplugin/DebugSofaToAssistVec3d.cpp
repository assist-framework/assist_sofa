#include <assist/sofaplugin/DebugSofaToAssistVec3d.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int DebugSofaToAssistVec3dClass = SofaFactory::RegisterClass()
.add_task<DebugSofaToAssistVec3d>()
;

}

