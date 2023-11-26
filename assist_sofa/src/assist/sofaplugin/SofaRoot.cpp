#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaRootClass = SofaFactory::RegisterClass()
.add_data<SofaRoot>();

}
