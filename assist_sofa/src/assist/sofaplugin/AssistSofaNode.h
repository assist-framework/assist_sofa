#pragma once

#include <assist/core/model/Context.h>
#include <boost/smart_ptr/intrusive_ptr.hpp>
#include <sofa/core/objectmodel/BaseData.h>

#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <sofa/simulation/MutationListener.h>

#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

class SofaVisitorEvent {
public:
    typedef enum {
        EVENT_START,
        EVENT_END
    } SOFA_TYPE;

    SofaVisitorEvent(sofa::simulation::Visitor* action,SOFA_TYPE type)
        : m_action(action)
        , m_type(type) {}

    sofa::simulation::Visitor* m_action;
    SOFA_TYPE m_type;
};

class SofaAccessor {
public:

    virtual sofa::simulation::Node * getSofa() const = 0;

    virtual core::InternalSignal<sofaplugin::SofaVisitorEvent> * getVisitorSignal() const = 0;

};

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
        if(strlen(name) > 0)
            res->setName(name);
        getSofaObject()->addObject(res);
        return boost::dynamic_pointer_cast<T>(res).get();
    }

    sofaplugin::AssistSofaNode * add_node(const char* name);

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



class AssistSofaNode : public AssistSofaNodeWrapper, public sofa::simulation::Node, public virtual core::BaseNode {
public:

    typedef sofa::simulation::Node::SPtr SPtr;

    class SofaNodeAccessor : public SofaAccessor {
    public:

        SofaNodeAccessor(sofaplugin::AssistSofaNode * r)
        : m_root(r) {}

        sofa::simulation::Node * getSofa() const override { return m_root->getSofaObject(); }

        core::InternalSignal<sofaplugin::SofaVisitorEvent> * getVisitorSignal() const override { return &m_root->signal_visitor; }

    private:
        sofaplugin::AssistSofaNode * m_root;
    };

    Params<SofaNodeAccessor> d_accessor;
    core::InternalSignal<SofaVisitorEvent> signal_visitor;

    AssistSofaNode()
    : d_accessor(_init(SofaNodeAccessor(this), "accessor","Accessor to sofa node"))
    , signal_visitor(d_accessor.toConnectable())
    , m_internalData(this)
    , m_sofa_ownership(this) {
        m_tid = std::this_thread::get_id();
        addListener(this);
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    sofa::simulation::Node * getSofaObject() const override { return m_sofa_ownership.get(); }

    core::ContainerContext * getContainerContext() const override;

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
                .add(getConnectableParams())
                ;
    }

    const char * getName() const override { return m_sofa_ownership->getName().c_str(); }

    // unsigned execID() override { return 0; }

    void executeVisitor(sofa::simulation::Visitor* action, bool precomputedOrder=false ) override {
        if (std::this_thread::get_id() == m_tid) {
            signal_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
            signal_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
        } else {
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
        }
    }


    // core::BaseConnectableOwner * getConnectableOwner() const override { return (core::BaseConnectableOwner *) this; }

    // const char * getHelp() const override { return "AssistSofaNode to forward visitors to assist"; }

private:
    core::InternalDataContainer m_internalData;
    sofa::simulation::Node::SPtr m_sofa_ownership;
    std::thread::id m_tid;
};


}

