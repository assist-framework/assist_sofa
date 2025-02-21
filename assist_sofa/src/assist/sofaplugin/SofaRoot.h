#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/vector.h>

#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/sofaplugin/SofaObject.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/core/type/FileName.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaOwner.h>

namespace assist::sofaplugin {

class SofaVisitorEvent : public core::TaskEvent {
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


class SofaRoot : public core::BaseNode, public virtual core::LocalTask::TaskContainer, public sofa::simulation::MutationListener {
public:

    typedef std::shared_ptr<SofaRoot> SPtr;
    typedef std::weak_ptr<SofaRoot> WPtr;


    class AssistNode : public sofa::simulation::graph::DAGNode {
      public:

        AssistNode(SofaRoot * r) : m_root(r) {}

        void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) override {
            m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
            sofa::simulation::graph::DAGNode::doExecuteVisitor(action,precomputedOrder);
            m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
        }

    private:
        SofaRoot * m_root;
    };

    class SofaRootAccessor {
    public:

        SofaRootAccessor(SofaRoot * r)
        : m_root(r)
        , m_init(false){}

        sofa::simulation::Node * getRoot() const { return m_root->getRoot(); }

        inline friend std::ostream& operator<< (std::ostream& out, const SofaRootAccessor& /*t*/) { return out; }

        inline friend std::istream& operator>>(std::istream& in, SofaRootAccessor& /*t*/) { return in; }

        friend inline bool operator<<(const core::DataEvent_Validity & /*dv*/,const SofaRootAccessor & val) {
            return val.m_init;

        }

        void setInitialise(bool b)
        {
            m_init = b;
        }

    private:
        SofaRoot * m_root;
        bool m_init;
    };

    Params<core::Filename> d_filename;
    Params<std::vector<std::string> > d_sofa_path;
    Params<double > d_dt;
    DataOut<SofaRootAccessor > d_accessor;
    SignalIn<TaskEvent_Any> d_signal;
    SignalOut<SofaVisitorEvent> d_visitor;

    SofaRoot()
    : d_filename(initParams(&d_filename,"filename","filename to scn sofa"))
    , d_sofa_path(initParams(&d_sofa_path,"sofa_path","External path to search for sofa data"))
    , d_dt(initParams(&d_dt,"dt","Override dt in sofa"))
    , d_accessor(initDataOut(&d_accessor,SofaRootAccessor(this), "root","Override dt in sofa"))
    , d_signal(initSignal(&d_signal, "step","Root accessor"))
    , d_visitor(initSignal(&d_visitor,"sofa_visitor","Signal Visitor"))
    , m_loaded(NULL) {
        sofa::core::objectmodel::BaseObjectDescription desc;
        m_node = sofa::simulation::Node::SPtr(new AssistNode(this));
        m_node->parse(&desc);
        m_node->addListener(this);

        installTask("dt_changed",[this](core::TaskEvent *){ getSofaObject()->setDt(d_dt.getValue()); })
        .addInputs(core::TaskInput_OnModification::create({&d_dt}));

        installTask("name_changed",[this](core::TaskEvent *){ getSofaObject()->setName(m_node->getName()); })
        .addInputs(core::TaskInput_OnModification::create({&d_name}));

        installTask("path_changed",[this](core::TaskEvent *){
            for (unsigned i=0;i<d_sofa_path.getValue().size();i++) {
                std::string path = assist::core::helper::FileRepository::getFullPath(d_sofa_path.getValue()[i]);
                if (path.empty()) {
                    std::cout << "Cannot load scene " << d_sofa_path.getValue()[i] << std::endl;
                    continue;
                }

                sofa::helper::system::DataRepository.addLastPath(path);
            }
        }).addInputs(core::TaskInput_OnModification::create({&d_sofa_path}));

        installTask("filename_changed",[this](core::TaskEvent *){
            init();
            if (! d_filename.getValue().empty()) {
                load_sofa();
            };
        }).addInputs(core::TaskInput_OnModification::create({&d_filename}));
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
    }

    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
        return core::InitSignalIn(name,help,this);
    }

    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
        return core::InitSignalOut(name,help,this);
    }

    const std::string & getName() const override { return d_name.getValue(); }

    void onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
        // auto sofa = getAssistNode(child);
        // if (sofa) sofa->setAssistContext(this);
    }

    void onEndAddObject(sofa::simulation::Node * /*parent*/, sofa::core::objectmodel::BaseObject * child) {
        // auto sofa = getAssistObject(child);
        // if (sofa) sofa->setAssistContext(this);
    }

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
        // auto node = getAssistNode(child);
        // if (node) node->setAssistContext(NULL);
    }

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
        // auto obj = getAssistObject(object);
        // if (obj) obj->setAssistContext(NULL);
    }

//    size_t getSofaId() const override {
//        return getId();
//    }

    sofa::simulation::Node * getRoot() const { return m_node.get(); }

    void setAssistContext(BaseDataSofaContext*) {
        std::cerr << "You cannot set a partent context to sofa root" << std::endl;
    }

    core::BaseConnectable * getConnectable(const std::string & name, const std::string & /*type*/) override {
        if (auto l = getParam(name).lock()) return l.get();
        return NULL;
    }

    void save_object(core::helper::TreeElement::SPtr node) override {
    }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }


#ifdef ASSIST_COMPATIBILITY
    core::BaseConnectable * getConnectable(const std::string & name, const std::string & type) {
        if (name.empty() && type=="data") {
            std::cerr << "You ccess the sofaroot with old format, update your scene !" << std::endl;
            return &d_accessor;
        }
        return GroupNode::getConnectable(name,type);
    }
#endif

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
#ifdef ASSIST_COMPATIBILITY
        size_t hash_id = std::hash<std::string>{}(root->getName());
        size_t old_id = getId();

        if (hash_id != old_id) {
            core::Context::getRootContext()->setId(this,hash_id);
            std::cerr << "WARNING SOFA HAS A DIFFERENT ID THAT ASSIST" << std::endl;
            core::Context::getRootContext()->compatibility_ids()[old_id] = core::Context::getRootContext()->getNode(hash_id);
        }
#endif
        if (root == NULL)
        {
            std::cout << "Error loadling sofa file : " << scene << std::endl;
            return;
        }

        while (root->object.size()) {
            m_node->moveObject(root->object[0]);
        }

        while (root->child.size()) {
            m_node->moveChild(root->child[0]);
        }

        m_loaded_filename = scene;
    }

    inline void load_sofa_root(core::helper::TreeElement::SPtr c) {
        if (c->Attribute("id")) {
            size_t id;
            c->getAttribute("id",id);
            auto node = core::Context::getRootContext()->getNode(id).lock();
            if (auto sofa = std::dynamic_pointer_cast<SofaObject>(node)) {
                sofa->load_object(c);
                return;
            } else if (auto sofa = std::dynamic_pointer_cast<SofaNode>(node)) {
                sofa->load_object(c);
                return;
            }
        }

        core::Context::getRootContext()->load_treeElement(c);
    }

    sofa::simulation::Node * getSofaObject() const { return m_node.get(); }

    core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseObject * obj) {
        if (m_loaded == NULL) return NULL;

        for (unsigned i=0;i<m_loaded->childs().size();i++) {
            if (m_loaded->childs()[i]->Value() == obj->getClassName()) {
                if (m_loaded->childs()[i]->Attribute("name") &&
                    m_loaded->childs()[i]->Attribute("name") != obj->getName()) continue;

                return m_loaded->childs()[i];
            }
        }

        return NULL;
    }

    core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseNode * node) {
        if (m_loaded == NULL) return NULL;

        for (unsigned i=0;i<m_loaded->childs().size();i++) {
            if (m_loaded->childs()[i]->Value() == "Node") {
                if (m_loaded->childs()[i]->Attribute("name") &&
                    m_loaded->childs()[i]->Attribute("name") != node->getName()) continue;

                return m_loaded->childs()[i];
            }
        }
        return NULL;
    }


    void load_object(core::helper::TreeElement::SPtr node) override {
        m_loaded = node;
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }

        if (! d_filename.getValue().empty()) {
            load_sofa();
        };

        for (unsigned i=0;i<node->childs().size();i++) {
            load_sofa_root(node->childs()[i]);
        }
    }

    void init() override {
        sofa::simulation::node::initRoot(getSofaObject());

        d_accessor.beginEdit().setInitialise(true);
        d_accessor.endEdit();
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
    sofa::simulation::Node::SPtr m_node;
    core::helper::TreeElement::SPtr m_loaded;
};

}
