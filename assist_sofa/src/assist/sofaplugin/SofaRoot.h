#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>

#include <sofa/core/ExecParams.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseComponent.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/MutationListener.h>
#include <sofa/simulation/Simulation.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/Locale.h>

#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/FileName.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/Signals.h>
#include <assist/sofaplugin/AssistSofaNode.h>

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

class SofaRoot : public virtual AssistSofaNodeWrapper,
                 public virtual core::BaseNode,
                 public virtual core::BaseLinkContainer,
                 public virtual core::BaseLocalTask,
                 public sofa::simulation::Node,
                 public sofa::simulation::MutationListener {
public:
    typedef std::shared_ptr<SofaRoot> SPtr;
    typedef std::weak_ptr<SofaRoot> WPtr;

    static const char * getDescription() {
        return R"(* The `SofaRoot` component provides a bridge between the Assist framework
                         * and a SOFA simulation root node. It exposes access to the underlying
                         * SOFA scene, synchronizes names and state, and offers control utilities
                         * such as animation, stepping, and visitor execution. This component
                         * serves as the main entry point for integrating and managing SOFA
                         * simulations within an Assist graph.)";
    }

    class SofaRootAccessor {
    public:

        SofaRootAccessor(sofaplugin::SofaRoot * r)
        : m_root(r) {}

        friend std::ostream& operator<< (std::ostream& out, const SofaRootAccessor& /*t*/) { return out; }

        friend std::istream& operator>>(std::istream& in, SofaRootAccessor& /*t*/) { return in; }

        bool isAnimated() const {
            return core::helper::Scheduler::hasSchedulingData(m_root);
        }

        void animate(double freq) const {
            if (auto s = core::helper::Scheduler::getSchedulingData(m_root)) {
                s->m_desiredEllapsedTime = freq;
            } else {
                core::helper::Scheduler::addScheduler(m_root, "SofaAnimate", std::bind(&SofaRootAccessor::step,this), freq);
            }
        }

        void step() const { m_root->step(); }

        sofa::simulation::Node * getRoot() const { return m_root->getSofaObject(); }

        void stop() const { core::helper::Scheduler::removeScheduler(m_root); }

        double getFPS() const {
            auto data = assist::core::helper::Scheduler::getSchedulingData(m_root);
            return data->m_fps;
        }

    private:
        sofaplugin::SofaRoot * m_root;
    };

    Params<std::string> d_sofa_path;
    DataLinkInOut<SofaRootAccessor > d_accessor;
    SignalOut<SofaVisitorEvent> d_visitor;

    sofa::core::objectmodel::DataCallback c_callback;

    SofaRoot()
    : d_sofa_path(_init("sofa_path", "External path to search for sofa data"))
    , d_accessor(_init(SofaRootAccessor(this), "root", "Root accessor for Sofa node"))
    , d_visitor(_init("visitor", "Signal to forward visitors in sofa"))
    , m_sofa_ownership(this)
    {
        d_name.add_callback([this](){
            if (d_name.getValue().getName() != name.getValue()) {
                name.setValue(d_name.getValue().getName());
            }
        });

        c_callback.addInput(&name);
        c_callback.addCallback([this](){
            if (d_name.getValue().getName() != name.getValue()) {
                d_name.beginEdit().update(name.getValue());
                d_name.endEdit();
            }
        });

        addListener(this);
        // initialize();

        m_tid = std::this_thread::get_id();
    }

    virtual ~SofaRoot() {
        while (object.size()) { removeObject(object[0]); }
        while (child.size()) { removeChild(child[0]); }
    }

    const char * getName() const override {
        return d_name.getValue().getName().c_str();
    }

    void setName(const std::string & n) {
        d_name.beginEdit().update(n);
        d_name.endEdit();
    }

    const char * getHelp() const override { return getDescription(); }

    const std::vector<core::BaseLink*> & getLinks() const { return m_links; }

    sofa::simulation::Node * getSofaObject() const override { return (sofa::simulation::Node * ) this; }

    void executeVisitor(sofa::simulation::Visitor* action, bool precomputedOrder=false ) override {
        if (std::this_thread::get_id() == m_tid) {
            d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
            d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
        } else {
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
        }
    }

    void onBeginAddChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override;

    void onBeginRemoveChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override;

    void onBeginAddObject(Node *parent,sofa::core::objectmodel::BaseObject *object) override;

    void onBeginRemoveObject(Node *parent, sofa::core::objectmodel::BaseObject *object) override;

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void initSofa() {

        sofa::simulation::node::initRoot(getSofaObject());
    }

    inline void step() { sofa::simulation::node::animate(this,getDt()); }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
                .add(getConnectableParams())
                .addContainer(m_links)
                .addContainer(m_data_out)
                .addContainer(getOutputSignals())
                ;
    }

    Iterable<core::Connection> getConnections() const override;

    bool isChild(core::BaseConnectableOwner * o) override;

    unsigned execID() override { return 0; }

    core::ContainerContext * getContainerContext() const override { return core::BaseNode::getContainerContext(); }

    core::BaseConnectableOwner * getConnectableOwner() const override { return (core::BaseConnectableOwner *) this; }

private:
    std::thread::id m_tid;
    sofa::simulation::Node::SPtr m_sofa_ownership;

};


class SofaNodeWrapper : public virtual AssistSofaNodeWrapper {
public:

    SofaNodeWrapper(sofa::simulation::Node * node)
    : m_node(node)
    , m_internalData(this) {}

    core::InternalDataContainer & internalData() override { return m_internalData; }

    sofa::simulation::Node * getSofaObject() const override { return m_node; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    core::ContainerContext * getContainerContext() const override {
        return dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext())->getContainerContext();
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeFilterIterable<core::BaseConnectable>(getSofaObject()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                            return sofaplugin::toAssistData(data);
                        });
    }

private:
    sofa::simulation::Node * m_node;
    core::InternalDataContainer m_internalData;
};



class AssistSofaNode : public virtual AssistSofaNodeWrapper, public sofa::simulation::Node, public virtual core::BaseLocalTask {
public:
    SignalOut<SofaVisitorEvent> d_visitor;

    AssistSofaNode()
    : d_visitor(_init("visitor", "Signal to forward visitors in sofa"))
    , m_internalData(this)
    , m_sofa_ownership(this) {
        m_tid = std::this_thread::get_id();
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~AssistSofaNode() { destroySentinelle(); }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    sofa::simulation::Node * getSofaObject() const override { return m_sofa_ownership.get(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    core::ContainerContext * getContainerContext() const override {
        return dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext())->getContainerContext();
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
                .addContainer(getOutputSignals())
                ;
    }

    const char * getName() const override { return m_sofa_ownership->getName().c_str(); }

    unsigned execID() override { return 0; }

    void executeVisitor(sofa::simulation::Visitor* action, bool precomputedOrder=false ) override {
        if (std::this_thread::get_id() == m_tid) {
            d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
            d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
        } else {
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
        }
    }

    core::BaseConnectableOwner * getConnectableOwner() const override { return (core::BaseConnectableOwner *) this; }

    const char * getHelp() const override { return "AssistSofaNode to forward visitors to assist"; }

private:
    core::InternalDataContainer m_internalData;
    sofa::simulation::Node::SPtr m_sofa_ownership;
    std::thread::id m_tid;
};

}
