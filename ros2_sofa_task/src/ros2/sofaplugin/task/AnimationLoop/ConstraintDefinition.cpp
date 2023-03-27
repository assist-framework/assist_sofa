#include <ros2/sofaplugin/task/AnimationLoop/ConstraintDefinition.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int ConstraintDefinitionClass = flow::RegisterObject("ConstraintDefinition")
.add<ConstraintDefinition>();

}

