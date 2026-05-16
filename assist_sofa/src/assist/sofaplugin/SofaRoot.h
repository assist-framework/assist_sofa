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
#include <sofa/helper/AdvancedTimer.h>

namespace sofa::helper {

extern void setCurRecords(type::vector<Record>* ptr);

}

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

    class SofaRootAccessor : public core::SignalContainer {
    public:

        core::InternalSignal<SofaVisitorEvent> signal_visitor;

        SofaRootAccessor(sofaplugin::SofaRoot * r)
        : signal_visitor(this)
        , m_root(r) {}

        SofaRootAccessor(const SofaRootAccessor& other)
        : signal_visitor(this) // NOUVEAU signal
        , m_root(other.m_root)
        {}

        SofaRootAccessor(SofaRootAccessor&& other)
        : signal_visitor(this)
        , m_root(other.m_root)
        {}

        SofaRootAccessor& operator=(const SofaRootAccessor& other) {
            if (this != &other) m_root = other.m_root;
            return *this;
        }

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

    sofa::core::objectmodel::DataCallback c_callback;

    SofaRoot()
    : d_sofa_path(_init("sofa_path", "External path to search for sofa data"))
    , d_accessor(_init(SofaRootAccessor(this), "root", "Root accessor for Sofa node"))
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

    const std::vector<core::BaseLink*> & getLinks() const { return m_links; }

    sofa::simulation::Node * getSofaObject() const override { return (sofa::simulation::Node * ) this; }

    void executeVisitor(sofa::simulation::Visitor* action, bool precomputedOrder=false ) override {
        if (std::this_thread::get_id() == m_tid) {
            d_accessor.getValue().signal_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
            d_accessor.getValue().signal_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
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

    inline void step() {
        static sofa::type::vector<sofa::helper::Record> s_sofa_records;
        // static const std::thread::id sofa_id = std::thread::id();

        if (assist::core::helper::AdvancedTimer::isActivatedTimer()) {
            assist::core::helper::AdvancedTimer::TimerRecord & records = assist::core::helper::AdvancedTimer::getRecords(std::this_thread::get_id());
            // records.setName("Sofa");

            s_sofa_records.clear();

            if (! records.isActivated()) sofa::helper::setCurRecords(NULL);
            else sofa::helper::setCurRecords(&s_sofa_records);
        }

        sofa::simulation::node::animate(this,getDt());

        if (!s_sofa_records.empty()) {
            assist::core::helper::AdvancedTimer::TimerRecord & records = assist::core::helper::AdvancedTimer::getRecords(std::this_thread::get_id());

            std::vector<assist::core::helper::AdvancedTimer::Record> & records_data = records.getRecords(records.getIdWork());
            const assist::core::helper::AdvancedTimer::Time_t & start = records.getStartPeriod(records.getIdWork());
            insert_in_records(s_sofa_records, records_data,start);

            s_sofa_records.clear();
        }

    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
                .add(getConnectableParams())
                .addContainer(m_links)
                .addContainer(m_data_out)
                ;
    }

    Iterable<core::Connection> getConnections() const override;

    bool isChild(core::BaseConnectableOwner * o) override;

    core::ContainerContext * getContainerContext() const override { return core::BaseNode::getContainerContext(); }

private:
    std::thread::id m_tid;
    sofa::simulation::Node::SPtr m_sofa_ownership;    


    static void insert_in_records(std::vector<assist::core::helper::AdvancedTimer::Record> & records,const assist::core::helper::AdvancedTimer::Time_t & start,
                                 assist::core::helper::AdvancedTimer::RecordType type, const std::string & name, long time_sofa,unsigned level,double d) {

        static std::set<std::string> s_sofa_timer_name;
        long start_value_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::time_point_cast<std::chrono::microseconds>(start).time_since_epoch()).count();
        long ell = time_sofa - start_value_us;

        int i = records.size();
        records.resize(i+1);

        while (i>=1) {
            long value_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::time_point_cast<std::chrono::microseconds>(records[i].start_time).time_since_epoch()).count();
            if (value_us<ell) break;
            records[i] = records[i-1];
            i--;
        }

        auto it = s_sofa_timer_name.find(name);
        if (it == s_sofa_timer_name.cend()) {
            s_sofa_timer_name.insert(name);
            it = s_sofa_timer_name.find(name);
        }

        records[i].label = (*it).c_str();
        records[i].type = type;
        records[i].level = level;
        records[i].valid = (type == assist::core::helper::AdvancedTimer::TIMER) ? false : true;
        records[i].data = d;
        records[i].start_time = start + std::chrono::microseconds(ell);
        records[i].end_time = records[i].start_time;
    }

    static void close_begin_in_records(std::vector<assist::core::helper::AdvancedTimer::Record> & records,const assist::core::helper::AdvancedTimer::Time_t & start,
                                      const std::string & name, long time_sofa) {

        int i = records.size()-1;
        while (i>=0) {
            if (records[i].label == name &&
                records[i].type == assist::core::helper::AdvancedTimer::TIMER &&
                records[i].valid == false) {

                long start_value_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::time_point_cast<std::chrono::microseconds>(start).time_since_epoch()).count();
                long ell = time_sofa - start_value_us;

                records[i].end_time = start + std::chrono::microseconds(ell);
                records[i].valid = true;
                return;
            }
            i--;
        }
    }

    static void insert_in_records(sofa::type::vector<sofa::helper::Record> & sofa_records, std::vector<assist::core::helper::AdvancedTimer::Record> & records_data,const assist::core::helper::AdvancedTimer::Time_t & start) {
        unsigned level = 0;
        for (unsigned i=0;i<sofa_records.size();i++) {
            std::string name = sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Step>::IdFactory::getName(sofa_records[i].id);

            if (sofa_records[i].type == sofa::helper::Record::RSTEP_BEGIN) {
                insert_in_records(records_data,start,assist::core::helper::AdvancedTimer::TIMER,
                                 name,sofa_records[i].time,level,0.0);
                level++;
            } else if (sofa_records[i].type == sofa::helper::Record::RSTEP_END) {
                close_begin_in_records(records_data,start,name,sofa_records[i].time);
                level--;
            } else if (sofa_records[i].type == sofa::helper::Record::RVAL_SET) {
                insert_in_records(records_data,start,assist::core::helper::AdvancedTimer::VALSET,
                                 name,sofa_records[i].time,level,sofa_records[i].val);
            }
        }
    }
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



class AssistSofaNode : public AssistSofaNodeWrapper, public sofa::simulation::Node, public core::ParamsContainer {
public:

    class SofaNodeAccessor : public core::SignalContainer {
    public:

        core::InternalSignal<SofaVisitorEvent> d_visitor;

        SofaNodeAccessor(sofaplugin::AssistSofaNode * r)
        : d_visitor(this)
        , m_root(r) {}

        SofaNodeAccessor(const SofaNodeAccessor& other)
        : d_visitor(this) // NOUVEAU signal
        , m_root(other.m_root)
        {}

        SofaNodeAccessor(SofaNodeAccessor&& other)
        : d_visitor(this)
        , m_root(other.m_root)
        {}

        SofaNodeAccessor& operator=(const SofaNodeAccessor& other) {
            if (this != &other) m_root = other.m_root;
            return *this;
        }

        sofa::simulation::Node * getSofa() const { return m_root->getSofaObject(); }

    private:
        sofaplugin::AssistSofaNode * m_root;
    };

    Params<SofaNodeAccessor> d_accessor;

    AssistSofaNode()
    : d_accessor(_init(SofaNodeAccessor(this), "accessor","Accessor to sofa node"))
    , m_internalData(this)
    , m_sofa_ownership(this) {
        m_tid = std::this_thread::get_id();
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    sofa::simulation::Node * getSofaObject() const override { return m_sofa_ownership.get(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    core::ContainerContext * getContainerContext() const override {
        return dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext())->getContainerContext();
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
                // .addContainer(getOutputSignals())
                ;
    }

    const char * getName() const override { return m_sofa_ownership->getName().c_str(); }

    // unsigned execID() override { return 0; }

    void executeVisitor(sofa::simulation::Visitor* action, bool precomputedOrder=false ) override {
        if (std::this_thread::get_id() == m_tid) {
            d_accessor.getValue().d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::Node::executeVisitor(action,precomputedOrder);
            d_accessor.getValue().d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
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
