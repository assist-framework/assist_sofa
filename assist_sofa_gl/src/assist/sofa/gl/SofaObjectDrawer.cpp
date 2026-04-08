#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/gl/SofaObjectDrawer.h>

namespace assist::sofaplugin::gl {

int SofaObjectDrawerClass = assist::gl::OpenglFactory::RegisterGL()
.add<SofaObjectDrawer>();



}
