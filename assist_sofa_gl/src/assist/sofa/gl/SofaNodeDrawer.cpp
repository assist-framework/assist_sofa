#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/gl/SofaNodeDrawer.h>

namespace assist::sofaplugin::gl {

int AssistNodeClass = assist::gl::OpenglFactory::RegisterGL()
.add<AssistNodeDrawer>()
.add<SofaNodeDrawer>();



}
