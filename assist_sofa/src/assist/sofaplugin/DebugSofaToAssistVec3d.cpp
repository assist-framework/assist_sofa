#include <assist/sofaplugin/DebugSofaToAssistVec3d.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int DebugSofaToAssistVec3dClass = SofaFactory::RegisterClass()
    .add_task<DebugSofaToAssistVec3d>("Debug task for converting and interacting with SOFA Vec3d data within the Assist framework.");


}

