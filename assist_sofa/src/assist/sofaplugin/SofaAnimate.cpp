#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaAnimateClass = core::ObjectFactory::RegisterObject()
.add<SofaAnimate>()
.add<SofaStep>()
.add<SofaUpdateMapping>()
.add<SofaSignal>();

}

