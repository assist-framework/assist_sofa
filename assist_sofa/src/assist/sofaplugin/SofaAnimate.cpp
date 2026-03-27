#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaAnimateClass = core::ObjectFactory::RegisterObject()
.add<SofaAnimate>(R"md(
Animates the Sofa simulation using the current frequency parameter.

**Inputs**
- `freq`: Time step for simulation update.

**Outputs**
- `root`: The Sofa simulation accessor.
)md")

.add<SofaStep>(R"md(
Performs one or more steps of the Sofa simulation in response to a signal.

**Inputs**
- `steps`: Number of simulation steps to perform.

**Outputs**
- `root`: The Sofa simulation accessor.
)md");


}

