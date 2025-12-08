#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/gl/SofaNodeDrawer.h>

namespace assist::sofaplugin::gl {

int AssistNodeClass = assist::gl::VisualFactory::RegisterClass()
.add_gl<SofaNodeDrawer>();



}
