#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/vector.h>

#include <assist/core/type/FileName.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/graph/DAGNode.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <assist/core/model/InternalData.h>
#include <sofa/simulation/MutationListener.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <sofa/simulation/Simulation.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class SofaRoot : public core::BaseNode, public core::BaseLinkContainer, public core::BaseSignalHandler  {
public:

    typedef std::shared_ptr<SofaRoot> SPtr;
    typedef std::weak_ptr<SofaRoot> WPtr;

    class SofaRootAccessor {
    public:

        SofaRootAccessor(SofaRoot * r)
        : m_root(r)
        , m_init(false){}

        sofa::simulation::Node * getRoot() const { return m_root->getSofaObject(); }

        inline friend std::ostream& operator<< (std::ostream& out, const SofaRootAccessor& /*t*/) { return out; }

        inline friend std::istream& operator>>(std::istream& in, SofaRootAccessor& /*t*/) { return in; }

        friend inline bool operator<<(const core::DataEvent_Validity & /*dv*/,const SofaRootAccessor & val) { return val.m_init; }

        void setInitialise(bool b) { m_init = b; }

    private:
        SofaRoot * m_root;
        bool m_init;
    };

    Params<core::Filename> d_filename;
    Params<std::vector<std::string> > d_sofa_path;
//    Params<double > d_dt;
    DataOut<SofaRootAccessor > d_accessor;
    SignalIn<TaskEvent_Any> d_signal;
    SignalOut<SofaVisitorEvent> d_visitor;
    sofa::core::objectmodel::DataCallback c_callback;

    SofaRoot()
    : d_filename(initParams(&d_filename,"filename","filename to scn sofa"))
    , d_sofa_path(initParams(&d_sofa_path,"sofa_path","External path to search for sofa data"))
//    , d_dt(initParams(&d_dt,"dt","Override dt in sofa"))
    , d_accessor(initDataOut(&d_accessor,SofaRootAccessor(this), "root","Override dt in sofa"))
    , d_signal(initSignal(&d_signal, "step","Root accessor"))
    , d_visitor(initSignal(&d_visitor,"sofa_visitor","Signal Visitor"))
    {
//        sofa::core::objectmodel::BaseObjectDescription desc;
        m_node = AssistNode::SPtr(new AssistNode());
//        m_node->parse(&desc);

//        d_dt.addCallback([this](){ getSofaObject()->setDt(d_dt.getValue()); });
//        d_name.addCallback([this](){ getSofaObject()->setName(m_node->getName()); });

        d_sofa_path.addCallback([this](){
            for (unsigned i=0;i<d_sofa_path.getValue().size();i++) {
                std::string path = assist::core::helper::FileRepository::getFullPath(d_sofa_path.getValue()[i]);
                if (path.empty()) {
                    std::cout << "Cannot load scene " << d_sofa_path.getValue()[i] << std::endl;
                    continue;
                }

                sofa::helper::system::DataRepository.addLastPath(path);
            }
        });

        d_filename.addCallback([this](){
            init();
            if (! d_filename.getValue().empty()) {
               load_sofa();
            };
        });

//        getSofaObject()->setName(core::BaseNode::getName());

        d_name.addCallback([this](){
            if (this->getName() != m_node->getName()) {
                this->getSofaObject()->setName(this->getName());
            }
        });

        c_callback.addInput({&m_node->name});
        c_callback.addCallback([this](){
            if (this->getName() != this->getSofaObject()->getName()) {
                this->setName(this->getSofaObject()->getName());
            }
        });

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

        while (m_node->object.size()) { m_node->removeObject(m_node->object[0]); }
        while (m_node->child.size()) { m_node->removeChild(m_node->child[0]); }
    }

    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
        return core::InitSignalIn(name,help,this);
    }

    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
        return core::InitSignalOut(name,help,this);
    }

    const std::string & getName() const override {
        return BaseNode::getName();
//        return m_node->getName();
    }

    sofa::simulation::Node * getSofaObject() { return m_node.get(); }

    std::string getClassName() {
        return getSofaObject()->getClassName();
    }

//    const std::string & getName() override {
//        return BaseNode::getName();
//    }

    void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) {
        d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
        m_node->executeVisitor(action,precomputedOrder);
        d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
    }

    void load_sofa() {
        if (d_filename.getValue().empty()) return;

        std::string scene = assist::core::helper::FileRepository::getFullPath(d_filename.getValue());
        if (scene.empty()) {
           std::cout << "Cannot load scene " << d_filename.getValue() << scene << std::endl;
           return;
        }

        if (m_loaded_filename == scene) return; //already initialized

        sofa::helper::system::DataRepository.addLastPath(scene);
        sofa::simulation::Node::SPtr root = sofa::simulation::node::load(scene);

        if (root == NULL)
        {
           std::cout << "Error loadling sofa file : " << scene << std::endl;
           return;
        }

    //        m_node = root;
        while (m_node->object.size()) { m_node->removeObject(m_node->object[0]); }
        while (m_node->child.size()) { m_node->removeChild(m_node->child[0]); }
        while (root->object.size()) { m_node->moveObject(root->object[0]); }
        while (root->child.size()) { m_node->moveChild(root->child[0]); }

        m_loaded_filename = scene;
    }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void init() override {
        sofa::simulation::node::initRoot(getSofaObject());

        d_accessor.beginEdit().setInitialise(true);
        d_accessor.endEdit();
    }

    virtual void unregisterOutputSignal(core::BaseSignalOut * s) {}

    virtual void registerOutputSignal(core::BaseSignalOut * s) {}

    void registerConnectable(core::BaseConnectable* l) {}

    void unregisterConnectable(core::BaseConnectable * l) {}

    void notify_connection(core::BaseConnectable * src,core::BaseConnectable * dst) {}

    void notify_disconnection(core::BaseConnectable * src,core::BaseConnectable * dst) {}

    core::ConnectableIterator::SPtr getConnectableIterator() {
        return core::ConnectableIterator::SPtr(new core::ConnectableIterator({}));
    }

    virtual core::BaseConnectable * getConnectable(const std::string & name) {
        sofa::core::objectmodel::BaseData * data;
        if (m_node->findDataLinkDest(data,name,NULL)) {
            sofa::core::objectmodel::BaseObject * owner = data->getOwner()->toBaseObject();
            if (! owner) {
                std::cerr << "The sofadata is nos owned by a BaseObject" << std::endl;
                return NULL;
            }
            auto assist = BaseAssistSofaObject::toAssist(owner);
            if (! assist) {
                std::cerr << "Cannot create assist Object" << std::endl;
                return NULL;
            }
            return assist->export_wrapper(data).get();
        }
        return NULL;
    }


    void animate() {
        if (core::helper::Scheduler::hasSchedulingData(this)) return;

        core::helper::Scheduler::addScheduler(this, "SofaAnimate", std::bind(&SofaRoot::step,this), 0);
    }

    void step() {
        sofa::simulation::node::animate(getSofaObject(),
                                        getSofaObject()->getDt());
    }

    void stop() {
        core::helper::Scheduler::removeScheduler(this);
    }

private:
    std::string m_loaded_filename;
    sofaplugin::AssistNode::SPtr m_node;
};

}
