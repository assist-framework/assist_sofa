#include "VecReader.h"
#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core
{

int VecReaderClass = core::RegisterObject("VecReader")
    // .add_task<VecReader<sofa::type::Vec3d, sofa::type::vector>>();
    .add_task<VecReader<assist::Vec3d, assist::core::vector>>();

}