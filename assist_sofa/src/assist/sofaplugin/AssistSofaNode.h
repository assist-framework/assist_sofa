#pragma once

#include <assist/core/model/Context.h>
#include <boost/smart_ptr/intrusive_ptr.hpp>
#include <memory>
#include <sofa/core/objectmodel/BaseData.h>

#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <sofa/simulation/MutationListener.h>

#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

class AssistSofaNode;

class AssistSofaNodeWrapper 
    : public virtual core::BaseConnectableOwner
    , public virtual core::InternalDataOwner
    , public sofa::simulation::MutationListener {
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


    template<class T,class... ARGS>
    T * add_sofa(const char * name,ARGS... args) {
        auto res = sofa::core::objectmodel::New<T>(args...);
        res->setName(name);
        getSofaObject()->addObject(res);
        return res.get();
    }

    sofaplugin::AssistSofaNode* add_node(const char* name);

    void onBeginAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        child->addListener(this);
    }

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        child->removeListener(this);
    }

    void onBeginAddObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseComponent *object) override {
        if (BaseAssistInSofaObject * res = dynamic_cast<BaseAssistInSofaObject *>(object)) {
            res->object_added_in_sofa();
        }
    }

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/, sofa::core::objectmodel::BaseComponent */*object*/) override {

    }

    virtual Iterable<core::BaseConnectable> getConnectable() const = 0;

private:
   bool m_detached;
};


}

