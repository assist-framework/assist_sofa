#include <assist/visual/NodeGuiFactory.h>
#include <assist/sofa/SofaObjectGui.h>

namespace assist::visual {

int sofaObjectGui = NodeGuiFactory::RegisterClass()
.add<sofaplugin::SofaObject,SofaObjectGui>();

}

