#include "VecWriter.h"
#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>


namespace assist::core
{

int VecWriterClass = core::ObjectFactory::RegisterObject()
.add<VecWriter<sofa::type::Vec3d, sofa::type::vector>>(R"md(
Writes vector positions to a file, either on modification or on external trigger.

**Inputs**
- `positions`: Vector of positions to write.
- `filePath`: Output file path.
- `flush`: Whether to flush after each write.
- `signalOnly`: If true, writes only when externally triggered.

**Outputs**
- (None)
)md");

}
