#include <assist/sofa/SofaLoader.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaLoaderClass = core::RegisterObject("SofaLoader")
.add_task<SofaLoader>();

}

