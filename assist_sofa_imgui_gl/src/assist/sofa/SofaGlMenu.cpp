#include <assist/sofa/SofaGlMenu.h>
#include <assist/gl/GLMenu.h>

namespace assist::sofaplugin {

int SofaGlMenuClass = gl::GLMenu::addMenu<SofaGlMenu>();

}
