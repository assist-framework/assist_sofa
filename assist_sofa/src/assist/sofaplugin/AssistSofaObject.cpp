#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

core::ContainerContext * AssistSofaObjectWrapper::getContainerContext() const {
    return dynamic_cast<SofaRoot*>(getSofa()->getContext()->getRootContext())->getContainerContext();
}

}

