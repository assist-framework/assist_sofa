#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/PinFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>

namespace assist::visual {

int sofaRootGui = NodeGuiFactory::RegisterClass()
.add<sofaplugin::SofaRoot,SofaRootNodeGui>();

static int sofaPins = PinFactory::Register()
    .add<sofaplugin::SofaParamsWrapper, SofaWrapperGui>(false)
    ;

}

