#include <assist/sofa/task/AnimationLoop/MotionCorrection.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int MotionCorrectionClass = core::RegisterObject("MotionCorrection")
.add_task<MotionCorrection>();

}

