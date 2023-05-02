#include <assist/sofa/task/FromSofaData.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int FromSofaDataClass = core::RegisterObject("FromSofaData")
.add_task<FromSofaData>();

}

//