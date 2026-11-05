#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

bool SofaRoot::isChild(core::BaseConnectableOwner * o) {
    if (core::BlockNode::isChild(o)) return true;

    for (unsigned i=0;i<this->object.size();i++) {
       auto assist = toAssistObject(this->object[i].get());
       if (assist == NULL) continue;
       if (assist->isChild(o)) return true;
    }

    for (unsigned i=0;i<this->child.size();i++) {
       auto assist = toAssistNode(this->child[i].get());
       if (assist == NULL) continue;
       if (assist->isDetached()) continue;
       if (assist->isChild(o)) return true;
    }

    return false;
}

Iterable<core::Connection> SofaRoot::getConnections() const {
    // Reuse the normal block connections/proxies. SOFA children are not Assist
    // BaseNodes and therefore supply their own recursively collected links.
    auto result = core::makeMultiIterable<core::Connection>();
    result.add(core::BlockNode::getConnections());

    std::vector<core::Connection> connections;
    for (const auto& object : this->object) {
        if (auto* assist = toAssistObject(object.get()))
            assist->getConnections(connections);
    }
    for (const auto& child : this->child) {
        if (auto* assist = toAssistNode(child.get()))
            assist->getConnections(connections);
    }
    if (!connections.empty())
        result.addContainer(std::move(connections));
    return result;
}

int SofaRootClass = assist::core::ObjectFactory::RegisterObject()
.add<SofaRoot>();


}
