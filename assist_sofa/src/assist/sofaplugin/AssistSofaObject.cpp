#include "assist/sofaplugin/AssistSofaContext.h"
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

core::ContainerContext * AssistSofaObjectWrapper::getContainerContext() const {
    auto root = getSofa()->getContext()->getRootContext();
    if(auto sofaroot = dynamic_cast<SofaRoot*>(root)){
        return sofaroot->getContainerContext();
    }
    else if (auto assistCtx = dynamic_cast<AssistSofaContext*>(root)){
        return assistCtx->getContainerContext();
    }
    else {
        std::cerr << "[AssistSofaObjectWrapper] No valid cast for getContainerContext" << std::endl;
        return NULL;
    }
    // return dynamic_cast<SofaRoot*>(getSofa()->getContext()->getRootContext())->getContainerContext();
}

}

