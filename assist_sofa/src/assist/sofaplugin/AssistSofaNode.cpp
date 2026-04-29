#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

core::ContainerContext * AssistSofaNode::getContainerContext() const {
    return dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext())->getContainerContext();
}

} // namespace assist
