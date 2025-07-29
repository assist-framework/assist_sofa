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

#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/Locale.h>
#include <assist/sofaplugin/AssistSofaTypes.h>

namespace assist::sofaplugin {

class SofaRootAccessor {
public:

    SofaRootAccessor(sofaplugin::AssistNode * r)
    : m_root(r)
    , m_init(false){}

    sofa::simulation::Node * getRoot() const { return m_root->getSofaObject(); }

    inline friend std::ostream& operator<< (std::ostream& out, const SofaRootAccessor& /*t*/) { return out; }

    inline friend std::istream& operator>>(std::istream& in, SofaRootAccessor& /*t*/) { return in; }

    friend inline bool operator<<(const core::DataEvent_Validity & /*dv*/,const SofaRootAccessor & val) { return val.m_init; }

    void setInitialise(bool b) { m_init = b; }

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

    void step() const {
        sofa::simulation::node::animate(m_root,
                                        m_root->getDt());
    }

    void stop() const {
        core::helper::Scheduler::removeScheduler(m_root);
    }

    double getFPS() const {
        auto data = assist::core::helper::Scheduler::getSchedulingData(m_root);
        return data->m_fps;
    }

private:
    sofaplugin::AssistNode * m_root;
    bool m_init;
};

class SofaRoot : public core::BaseNode, public core::BaseLinkContainer  {
private:
    sofaplugin::AssistNode::SPtr m_node;

public:
    typedef std::shared_ptr<SofaRoot> SPtr;
    typedef std::weak_ptr<SofaRoot> WPtr;

    Params<std::string> d_sofa_path;
    DataLinkInOut<SofaRootAccessor > d_accessor;
//    SignalIn<TaskEvent_Any> d_signal;
    SignalOut<SofaVisitorEvent> d_visitor;
    sofa::core::objectmodel::DataCallback c_callback;

    SofaRoot()
    : m_node(AssistNode::SPtr(new AssistNode()))
    , d_sofa_path(initParams(&d_sofa_path,"sofa_path","External path to search for sofa data"))
//    , d_dt(initParams(&d_dt,"dt","Override dt in sofa"))
    , d_accessor(initLink(&d_accessor,SofaRootAccessor(m_node.get()), "root", "Override dt in sofa"))
//    , d_signal(initSignal(&d_signal, "step","Root accessor"))
    , d_visitor(initSignal(&d_visitor,"sofa_visitor","Signal Visitor"))
    {
//        sofa::core::objectmodel::BaseObjectDescription desc;

//        m_node->parse(&desc);

//        d_dt.signal_modification.add_callback([this](){ getSofaObject()->setDt(d_dt.getValue()); });
//        d_name.signal_modification.add_callback([this](){ getSofaObject()->setName(m_node->getName()); });

//        d_sofa_path.signal_modification.add_callback([this](){
//                std::string path = assist::core::helper::FileRepository::getFullPath(d_sofa_path.getValue());

//                if (! assist::core::helper::FileRepository::exists(path)) {
//                    std::cerr << "Cannot set sofa path to " << d_sofa_path.getValue() << std::endl;
//                    return;
//                }

//                if (assist::core::helper::FileRepository::isDirectory(path)) {
//                    std::cout << "IS DIRECTORY " << path+"/" << std::endl;
//                    sofa::helper::system::SetDirectory p(path+"/");
//                    sofa::helper::system::DataRepository.addLastPath(path+"/");
//                } else {
//                    auto parent = assist::core::helper::FileRepository::getParentDirectory(path);
//                    std::cout << "IS FILE PARENT " << path+"/" << std::endl;
//                    sofa::helper::system::SetDirectory p(parent+"/");
//                    sofa::helper::system::DataRepository.addLastPath(parent+"/");
//                }
//        });

//        d_filename.signal_modification.add_callback([this](){
//            init();
//            if (! d_filename.getValue().empty()) {
//               load_sofa();
//            };
//        });

//        getSofaObject()->setName(core::BaseNode::getName());

        d_name.signal_modification.add_callback([this](core::TaskEvent_Modification*){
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

        // std::cout << "SCENE PATH="  << assist::core::helper::FileRepository::getScenePath() << std::endl;
        // sofa::helper::system::SetDirectory chdir (assist::core::helper::FileRepository::getScenePath());
        //Add scene path in search path of sofa
//        auto path = assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath());
//        sofa::helper::system::DataRepository.addLastPath(path);
        // sofa::helper::system::SetDirectory chdir ( assist::core::helper::FileRepository::getScenePath() );
        // std::cout << "SET PATH = " << path+"/." << std::endl;

        // sofa::helper::system::TemporaryLocale locale(LC_NUMERIC, "C");
//        sofa::helper::system::SetDirectory set("/home/hadrien/travail/forge.icube.unistra.fr/sofa/sperry/scenes/Demos/Full-Simu/Shared-Control_FIX_IIWA/Flow");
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

    const char * getName() const override {
        return BaseNode::getName();
//        return m_node->getName();
    }

    const std::string getPath() const override { return getName(); }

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



    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void init() override {
        sofa::simulation::node::initRoot(getSofaObject());
//        getSofaObject()->init(sofa::core::execparams::defaultInstance());
//        getSofaObject()->initialize();
//        sofa::simulation::node::initRoot(getSofaObject());
//        sofa::simulation::node::initTextures(getSofaObject());
//        sofa::simulation::node::init(getSofaObject());

        d_accessor.beginEdit().setInitialise(true);
        d_accessor.endEdit();
    }

    void notify_connection(core::BaseConnectable * /*src*/,core::BaseConnectable * /*dst*/) {}

    void notify_disconnection(core::BaseConnectable * /*src*/,core::BaseConnectable * /*dst*/) {}

    virtual core::BaseConnectable * getSofaConnectable(const std::string & path,unsigned n) {
        std::string obj_path = std::string("@") + path.substr(0,n);;
//        std::cout << "OBJECT PATH=[" << obj_path << "]" << std::endl;
        sofa::core::objectmodel::BaseObject * owner;
        if (m_node->findLinkDest(owner,obj_path,NULL)) {
            auto assist = toAssist(owner);
            if (! assist) {
                std::cerr << "Cannot create assist Object" << std::endl;
                return NULL;
            }

            std::string data = path.substr(n+1);
            return assist->getConnectable(data);
        } else {
            std::cerr << "Cannot find object with path " << obj_path << std::endl;
        }
        return NULL;
    }

    virtual core::BaseConnectable * getAssistConnectable(const std::string & name) {
        auto it = getConnectableIterator();
        while (!it->end()) {
            core::BaseConnectable * pin = it->get();
            if (pin->getName() == name) return pin;
            it->next();
        }
        return NULL;
    }


    virtual core::BaseConnectable * getConnectable(const std::string & path) {
        auto n = path.find('.');
        if (n==path.npos) return getAssistConnectable(path);
        else return getSofaConnectable(path,n);
    }

private:
    std::string m_loaded_filename;

};

}
