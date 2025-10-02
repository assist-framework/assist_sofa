#include "VecWriter.h"
#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>


namespace assist::core
{

int VecWriterClass = core::RegisterObject("VecWriter")
    .add_task<VecWriter<sofa::type::Vec3d, sofa::type::vector>>();

}