#include <assist/visual/NodeGuiFactory.h>
#include <assist/sofa/SofaNodeGui.h>

namespace assist::visual {
#ifdef NOGROUP
int sofaNodeGui = NodeGuiFactory::RegisterClass()
.add<sofaplugin::SofaNode,SofaNodeGui>();
#endif
}

