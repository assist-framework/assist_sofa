#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>

#include <sofa/core/ExecParams.h>
#include <sofa/simulation/Node.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/Node.h>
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

namespace assist::sofaplugin {

class SofaRoot;
class AssistSofaObjectWrapper;
class AssistSofaNodeWrapper;
class AssistSofaParamsWrapper;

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

    inline void step() const;

    inline sofa::simulation::Node * getRoot() const;

    void stop() const {
        core::helper::Scheduler::removeScheduler(m_root);
    }

    double getFPS() const {
        auto data = assist::core::helper::Scheduler::getSchedulingData(m_root);
        return data->m_fps;
    }

private:
    sofaplugin::SofaRoot * m_root;
};

class SofaRoot : public core::BaseNode,
                 public core::BaseLinkContainer,
                 public core::SignalContainer,
                 public sofa::simulation::Node,
                 public sofa::simulation::MutationListener,
                 public core::ContainerContext {
public:
    typedef std::shared_ptr<SofaRoot> SPtr;
    typedef std::weak_ptr<SofaRoot> WPtr;

    Params<std::string> d_sofa_path;
    DataLinkInOut<SofaRootAccessor > d_accessor;
//    SignalIn<TaskEvent_Any> d_signal;
    core::Signal<SofaVisitorEvent> d_visitor;
    sofa::core::objectmodel::DataCallback c_callback;

    SofaRoot()
    : d_sofa_path(_init("sofa_path", "External path to search for sofa data"))
    , d_accessor(_init(SofaRootAccessor(this), "root", "Root accessor for Sofa node"))
    , d_visitor(this)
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
    }

    virtual ~SofaRoot() {
        // auto obj = m_node->object;
        // auto child = m_node->child;
        // for (unsigned i=0;i<obj.size();i++) {
        //     onBeginRemoveObject(m_node.get(),obj[i].get());
        // }

        // for (unsigned i=0;i<child.size();i++) {
        //     onBeginRemoveChild(m_node.get(),child[i].get());
        // }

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

    const std::vector<core::BaseLink*> & getLinks() const { return m_links; }

    std::string getPath() const override { return getName(); }

    ContainerContext * getParent() override { return m_context; }

    sofa::simulation::Node * getSofaObject() { return this; }

    core::BaseBlockAccessorInput * exportInput(core::BaseConnectable * ) { return NULL; }

    core::BaseBlockAccessorOutput * exportOutput(core::BaseConnectable * ) { return NULL; }

    void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) {
        d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
        executeVisitor(action,precomputedOrder);
        d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
    }

    void onBeginAddChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override;

    void onBeginRemoveChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override;

    void onBeginAddObject(Node *parent,sofa::core::objectmodel::BaseObject *object) override;

    void onBeginRemoveObject(Node *parent, sofa::core::objectmodel::BaseObject *object) override;

    // void onBeginAddObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) override {
        // toAssist(object)->object_added_in_sofa();
    // }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void initSofa() {
        sofa::simulation::node::initRoot(getSofaObject());
    }

    inline void step() {
        sofa::simulation::node::animate(this,getDt());
    }

    static AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj);

    static AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data);

    static AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj);

    bool nameExists(const std::string & n) const {

    }

    std::string getPath(const std::string & c) const {

    }

    std::shared_ptr<core::BaseNode> getNodeSptr(core::BaseNode * node) {

    }

    void addNode(std::shared_ptr<core::BaseNode> n) {

    }

    void delNode(std::shared_ptr<core::BaseNode> n) {

    }

    const std::vector<std::shared_ptr<core::BaseNode> > & getNodes() {

    }

    core::Iterable<core::BaseConnectable>::AnyIterable getConnectable() override {
        auto params = core::makeTransformIterable<core::BaseConnectable>(m_params,[](core::BaseParams* p){ return p->getConnectable(); });

        return core::makeMultiIterable<core::BaseConnectable>(params,m_links,m_data_out);
    }

private:
    std::unordered_map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<AssistSofaObjectWrapper>> m_objects_wrapper;
    std::unordered_map<sofa::core::objectmodel::BaseData *,std::shared_ptr<AssistSofaParamsWrapper>> m_data_wrapper;
    std::unordered_map<sofa::simulation::Node *,std::shared_ptr<AssistSofaNodeWrapper>> m_nodes_wrapper;
    sofa::simulation::Node::SPtr m_sofa_ownership;
};

inline void SofaRootAccessor::step() const { m_root->step(); }

inline sofa::simulation::Node * SofaRootAccessor::getRoot() const { return m_root->getSofaObject(); }


static inline AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj) {
    return SofaRoot::toAssistObject(obj);
}

static inline AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject::SPtr obj) {
    return SofaRoot::toAssistObject(obj.get());
}

static inline AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj) {
    return SofaRoot::toAssistNode(obj);
}

static inline AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node::SPtr obj) {
    return SofaRoot::toAssistNode(obj.get());
}

static inline AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data) {
    return SofaRoot::toAssistData(data);
}

}
