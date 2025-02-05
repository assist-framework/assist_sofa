#include <assist/visual/NodeGuiFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>

namespace assist::visual {

int sofaRootGui = NodeGuiFactory::RegisterClass()
.add<sofaplugin::SofaRoot,SofaRootNodeGui>();

}

