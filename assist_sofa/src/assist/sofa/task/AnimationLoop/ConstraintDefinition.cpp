#include <assist/sofa/task/AnimationLoop/ConstraintDefinition.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int ConstraintDefinitionClass = core::RegisterObject("ConstraintDefinition")
.add_task<ConstraintDefinition>();

}

