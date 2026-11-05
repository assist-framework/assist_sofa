#include "assist/sofaplugin/AssistSofaContext.h"
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

core::ContainerContext * AssistSofaObjectWrapper::getContainerContext() const {
    auto root = getSofa()->getContext()->getRootContext();
    if(auto sofaroot = dynamic_cast<SofaRoot*>(root)) return static_cast<core::ContainerContext*>(sofaroot);
    else if (auto assistCtx = dynamic_cast<AssistSofaContext*>(root)) return assistCtx->getContainerContext();
    else return NULL;
}

}

