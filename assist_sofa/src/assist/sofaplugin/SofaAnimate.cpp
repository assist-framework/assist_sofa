#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaAnimateClass = core::RegisterObject("SofaAnimate")
.add_task<SofaAnimate>();

}

