#include <ros2/sofaplugin/task/AnimationLoop/MotionCorrection.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int MotionCorrectionClass = flow::RegisterObject("MotionCorrection")
.add<MotionCorrection>();

}

