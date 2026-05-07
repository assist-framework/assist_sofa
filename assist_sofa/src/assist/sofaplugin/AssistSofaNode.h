#pragma once

#include <assist/core/model/Context.h>
#include <sofa/core/objectmodel/BaseData.h>

#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>

#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

class AssistSofaNodeWrapper : public virtual core::BaseConnectableOwner, public virtual core::InternalDataOwner {
public:

    AssistSofaNodeWrapper()
    : m_detached(false) {}

    virtual sofa::simulation::Node * getSofaObject() const = 0;

    const char * getName() const override { return getSofaObject()->getName().c_str(); }

    void getConnections(std::vector<core::Connection> & connections) const {
        for (auto c : this->getConnectable()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }

        for (unsigned i=0;i<getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i]);
            if (assist == NULL) continue;
            assist->getConnections(connections);
        }

        for (unsigned i=0;i<getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i]);
            if (assist == NULL) continue;
            assist->getConnections(connections);
        }
    }

    bool isDetached() { return m_detached; }

    void setDetached(bool b) { m_detached = b; }

    virtual core::ContainerContext * getContainerContext() const override = 0;

    bool isChild(core::BaseConnectableOwner * o) {
        if (o == this) return true;

        for (unsigned i=0;i<this->getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        for (unsigned i=0;i<this->getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isDetached()) continue;
            if (assist->isChild(o)) return true;
        }

        return false;
   }

    virtual Iterable<core::BaseConnectable> getConnectable() const = 0;

private:
   bool m_detached;
};


}

