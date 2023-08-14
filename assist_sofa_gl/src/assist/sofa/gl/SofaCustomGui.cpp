#include <assist/sofa/gl/SofaCustomGui.h>
#include <assist/gl/GLRenderingMenuFactory.h>

namespace assist::sofaplugin {

int SofaCustomGuiClass = gl::GLRenderingMenuFactory::RegisterClass()
.add<SofaCustomGui>();

}
