#include <assist/sofa/task/AnimationLoop/ConstraintResolution.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int ConstraintResolutionClass = core::RegisterObject("ConstraintResolution")
.add<ConstraintResolution>();

}

