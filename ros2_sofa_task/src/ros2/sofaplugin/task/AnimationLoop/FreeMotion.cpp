#include <ros2/sofaplugin/task/AnimationLoop/FreeMotion.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int FreeMotionClass = flow::RegisterObject("FreeMotion")
.add<FreeMotion>();

}

