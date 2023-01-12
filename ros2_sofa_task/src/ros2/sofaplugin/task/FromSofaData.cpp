#include <ros2/sofaplugin/task/FromSofaData.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

int FromSofaDataClass = flow::RegisterObject("FromSofaData")
.add<FromSofaData>();

}

//