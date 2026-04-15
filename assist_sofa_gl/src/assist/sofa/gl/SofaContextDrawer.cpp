#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/gl/SofaContextDrawer.h>

namespace assist::sofaplugin::gl {

int SofaContextDrawerClass = assist::gl::OpenglFactory::RegisterGL()
.add<SofaContextDrawer>();



}
