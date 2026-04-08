#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/gl/SofaRootDrawer.h>

namespace assist::sofaplugin::gl {

int SofaRootDrawerClass = assist::gl::OpenglFactory::RegisterGL()
.add<SofaRootDrawer>();



}
