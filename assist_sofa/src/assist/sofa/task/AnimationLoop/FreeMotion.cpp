#include <assist/sofa/task/AnimationLoop/FreeMotion.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int FreeMotionClass = core::RegisterObject("FreeMotion")
.add_task<FreeMotion>();

}

