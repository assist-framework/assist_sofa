#pragma once

#include <assist/core/model/Context.h>
#include <boost/smart_ptr/intrusive_ptr.hpp>
#include <sofa/core/objectmodel/BaseData.h>

#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <sofa/simulation/MutationListener.h>

#include <functional>
#include <utility>
#include <vector>

#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaNodeCategory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

class SofaVisitorEvent {
public:
    using DeferredTask = std::function<void()>;

    typedef enum {
        EVENT_START,
        EVENT_END
    } SOFA_TYPE;

    SofaVisitorEvent(sofa::simulation::Visitor* action, SOFA_TYPE type,
                     std::vector<DeferredTask>* deferred = nullptr)
        : m_action(action)
        , m_type(type)
        , m_deferred(deferred) {}

    /**
     * Run work immediately when the event is synthetic, or queue it until the
     * current visitor-listener notification has returned.  The latter is
     * required for listeners which may themselves launch SOFA visitors: the
     * originating signal input is no longer marked as executing when deferred
     * work is drained.
     */
    void defer(DeferredTask task) const {
        if (m_deferred)
            m_deferred->push_back(std::move(task));
        else
            task();
    }

    sofa::simulation::Visitor* m_action;
    SOFA_TYPE m_type;

private:
    std::vector<DeferredTask>* m_deferred = nullptr;
};

void notifySofaVisitor(core::InternalSignal<SofaVisitorEvent>& signal,
                       sofa::simulation::Visitor* action,
                       SofaVisitorEvent::SOFA_TYPE type);

class SofaAccessor {
public:

    virtual sofa::simulation::Node * getSofa() const = 0;

    virtual core::InternalSignal<sofaplugin::SofaVisitorEvent> * getVisitorSignal() const = 0;

};

class AssistSofaNodeWrapper 
    : public virtual core::BaseConnectableOwner
    , public virtual core::InternalDataOwner
    , public sofa::simulation::MutationListener {
public:

    AssistSofaNodeWrapper()
    : m_detached(false) {}

    virtual sofa::simulation::Node * getSofaObject() const = 0;

    virtual void notifyVisitor(sofa::simulation::Visitor *, SofaVisitorEvent::SOFA_TYPE) {}

    virtual core::InternalSignal<SofaVisitorEvent> * getVisitorSignal() const = 0;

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

    core::ContainerContext * getContainerContext() const override = 0;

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

    sofa::simulation::Node * add_node(const char* name);

    void watchSofaSubtree(sofa::simulation::Node * node) {
        node->addListener(this);
        for (auto & child : node->child) watchSofaSubtree(child.get());
    }

    void unwatchSofaSubtree(sofa::simulation::Node * node) {
        node->removeListener(this);
        for (auto & child : node->child) unwatchSofaSubtree(child.get());
    }

    void onBeginAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        watchSofaSubtree(child);
    }

    void onBeginRemoveChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override {
        unwatchSofaSubtree(child);
        if (!isPromotingSofaNode(parent) && !isPromotingSofaNode(child)) releaseSofaWrappers(child);
    }

    void onBeginAddObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseComponent *object) override {
        if (BaseAssistInSofaObject * res = dynamic_cast<BaseAssistInSofaObject *>(object)) {
            res->object_added_in_sofa();
        }
    }

    void onBeginRemoveObject(sofa::simulation::Node *parent, sofa::core::objectmodel::BaseComponent *object) override {
        if (!isPromotingSofaNode(parent)) releaseSofaObjectWrappers(object);
    }

    virtual Iterable<core::BaseConnectable> getConnectable() const = 0;

private:
   bool m_detached;
};



void executeSofaVisitorWithSignals(sofa::simulation::Node * root, sofa::simulation::Visitor * action, bool precomputedOrder, std::thread::id signalThread);

// Only ASSIST-created nodes use this class. External SOFA nodes are represented
// by SofaNodeWrapper and must never be assumed to inherit from AssistSofaNode.
class AssistSofaNode : public AssistSofaNodeWrapper, public sofa::simulation::Node, public virtual core::BaseNode {
public:
    std::type_index getCategoryType() const override {
        return typeid(SofaNodeCategory);
    }
    typedef sofa::simulation::Node::SPtr SPtr;

    class SofaNodeAccessor : public SofaAccessor {
    public:
        SofaNodeAccessor(AssistSofaNode * node) : m_node(node) {}
        sofa::simulation::Node * getSofa() const override { return m_node; }
        core::InternalSignal<SofaVisitorEvent> * getVisitorSignal() const override { return &m_node->signal_visitor; }
    private:
        AssistSofaNode * m_node;
    };

    Params<SofaNodeAccessor> d_accessor;
    core::InternalSignal<SofaVisitorEvent> signal_visitor;

    AssistSofaNode()
    : d_accessor(_init(SofaNodeAccessor(this), "accessor", "Accessor to SOFA node"))
    , signal_visitor(d_accessor.toConnectable())
    , m_tid(std::this_thread::get_id()) {
        addListener(this);
    }

    sofa::simulation::Node * getSofaObject() const override { return const_cast<AssistSofaNode *>(this); }
    core::ContainerContext * getContainerContext() const override;
    const char * getName() const override { return sofa::simulation::Node::getName().c_str(); }
    core::InternalSignal<SofaVisitorEvent> * getVisitorSignal() const override { return const_cast<core::InternalSignal<SofaVisitorEvent>*>(&signal_visitor); }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
            .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData * data) { return sofaplugin::toAssistData(data); })
            .add(getConnectableParams());
    }

    void notifyVisitor(sofa::simulation::Visitor * action, SofaVisitorEvent::SOFA_TYPE type) override {
        notifySofaVisitor(signal_visitor, action, type);
    }

    void inheritInitialization(bool value) { initialized = value; }

    void executeVisitor(sofa::simulation::Visitor * action, bool precomputedOrder=false) override {
        if (std::this_thread::get_id() == m_tid) {
            if (auto * wrapper = findAssistNode(this)) wrapper->notifyVisitor(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
            if (auto * wrapper = findAssistNode(this)) wrapper->notifyVisitor(action,SofaVisitorEvent::EVENT_END);
        } else {
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
        }
    }

private:
    std::thread::id m_tid;
};


}
