#include "ArraysVectorsConv.h"
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int ArraysVectorsConvClass = core::RegisterObject("ArraysVectorsConv")
.add_task<ArraysVectorsConv>();

}
