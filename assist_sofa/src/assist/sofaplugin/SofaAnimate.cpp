#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaAnimateClass = core::RegisterObject("SofaAnimate")
.add_task<SofaAnimate>();

}

