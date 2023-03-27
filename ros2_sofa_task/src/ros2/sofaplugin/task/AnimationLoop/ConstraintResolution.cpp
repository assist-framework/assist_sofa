#include <ros2/sofaplugin/task/AnimationLoop/ConstraintResolution.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int ConstraintResolutionClass = flow::RegisterObject("ConstraintResolution")
.add<ConstraintResolution>();

}

