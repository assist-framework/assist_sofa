#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

core::BaseConnectableOwner * AssistSofaNode::getConnectableOwner() const {
    if (auto ctx = dynamic_cast<SofaRoot*>(m_node->getContext()->getRootContext())) return ctx->getConnectableOwner();
    return NULL;
}

} // namespace assist
