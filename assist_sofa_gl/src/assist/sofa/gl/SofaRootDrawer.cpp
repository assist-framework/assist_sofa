#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/gl/SofaRootDrawer.h>

namespace assist::sofaplugin::gl {

int SofaRootDrawerClass = assist::gl::VisualFactory::RegisterClass()
.add_gl<SofaRoot,SofaRootDrawer>();



}
