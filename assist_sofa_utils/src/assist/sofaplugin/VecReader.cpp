#include "VecReader.h"
#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core
{

int VecReaderClass = core::ObjectFactory::RegisterObject()
// .add_task<VecReader<sofa::type::Vec3d, sofa::type::vector>>();
.add<VecReader<assist::Vec3d, std::vector>>(R"md(
Reads frames of vector data from a file and outputs them sequentially.

**Inputs**
- `filePath`: Path to the input file.
- `tick`: Signal to read the next frame.
- `loop`: Whether to loop back at the end.
- `startLine`, `endLine`: Playback range.

**Outputs**
- `positions`: Vector of positions for the current frame.
)md");

}
