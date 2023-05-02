#include <assist/sofa/task/ToSofaData.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int ToSofaDataClass = core::RegisterObject("ToSofaData")
.add_task<ToSofaData>();

}

