#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaAnimateClass = core::RegisterObject()
.add_task<SofaAnimate>("Task for animating and updating SOFA scene objects during simulation steps.");


}

