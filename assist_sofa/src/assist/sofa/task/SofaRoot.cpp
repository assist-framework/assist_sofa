#include <assist/sofa/task/SofaRoot.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaRootClass = core::RegisterObject("SofaRoot")
.add_data<SofaRoot>()
.add_task<SofaContext>();

}

//
