#include <ros2/sofaplugin/task/ToSofaData.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int ToSofaDataClass = flow::RegisterObject("ToSofaData")
.add<ToSofaData>();

}

