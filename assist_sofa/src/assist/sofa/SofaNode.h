#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/Pair.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/Context.h>
#include <assist/sofa/SofaObject.h>
#include <assist/core/factory/TaskFactory.h>
#include <sofa/simulation/MutationListener.h>

namespace assist::sofaplugin {

class SofaNode;

class PinSofaNode : public assist::core::BaseDataLinkIn {
public:

   PinSofaNode(const BaseLink::InitLink & init,SofaNode * node);

   virtual ~PinSofaNode() {
       if (m_owner)
           m_owner->unregisterInputLink(this);
   }

    core::BaseDataContainer * getLinked() const override;

    bool isConnected() const override { return getLinked()!=NULL; }

    bool canConnect(const std::type_info & l) override;

    void connect(core::BaseDataContainer * l) override;

    void disconnect(core::BaseDataContainer * l = NULL) override;

    const std::type_info& getTypeInfo() const { return typeid(PinSofaNode);}

    core::InternalDataContainer & internalData() override { return m_internalData; }

private:
    core::InternalDataContainer m_internalData;
    SofaNode * m_node;
    core::helper::CanCast::UPtr m_caster;
};

class SofaNode : public core::TaskNode, public sofa::simulation::MutationListener {
public:
    typedef std::shared_ptr<SofaNode> SPtr;

    class DataSofaNode : public BaseDataSofaContext {
    public:

        DataSofaNode(SofaNode * root)
        : m_root(root) {}

        inline friend std::istream& operator >> ( std::istream& in, DataSofaNode& ) { return in; }

        inline friend std::ostream& operator << ( std::ostream& out, const DataSofaNode& ) { return out; }

        sofa::simulation::Node::SPtr getRoot() const override { return m_root->getSofaObject(); }

    private:
        SofaNode * m_root;
    };

    DataOut<DataSofaNode> d_context;
    PinSofaNode d_sofa_object;

    SofaNode(bool dynamic = false)
    : d_context(initData(&d_context,DataSofaNode(this), "context","root of sofa"))
    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_dynamic(dynamic) {
        sofa::core::objectmodel::BaseObjectDescription desc;
        auto r = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        setRoot(r);
        setSofaId();

        d_name.addCallback([this](){
            m_root->setName(d_name.getValue());
        });

        m_nameCallback.addInput(&m_root->name);
        m_nameCallback.addCallback([this]() { setSofaId(); });
    }

    SofaNode(sofa::simulation::Node::SPtr root,bool dynamic = false)
    : d_context(initData(&d_context,DataSofaNode(this), "context","root of sofa"))
    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_dynamic(dynamic) {
        setRoot(root);
        setSofaId();

        d_name.setValue(root->getName());
        d_name.addCallback([this](){
            m_root->setName(d_name.getValue());
        });

        m_nameCallback.addInput(&m_root->name);
        m_nameCallback.addCallback([this]() { setSofaId(); });
    }

    virtual ~SofaNode() {
        auto vec = m_root->getNodeObjects();
        for (unsigned i=0;i<vec.size();i++) {
            m_root->removeObject(vec[i]);
        }

//        {
//            std::vector<sofa::core::objectmodel::BaseObject*> object_to_delete;
//            for (auto it = getSofaObject()->object.begin();it!=getSofaObject()->object.end();it++) object_to_delete.push_back((*it).get());
//            for (unsigned i=0;i<object_to_delete.size();i++) {
//                getSofaObject()->removeObject(object_to_delete[i]);
////                onEndRemoveObject(getSofaObject().get(),object_to_delete[i]);
//            }
//        }
//        {
//            std::vector<sofa::simulation::Node *> node_to_delete;
//            for (auto it = getSofaObject()->child.begin();it!=getSofaObject()->child.end();it++) node_to_delete.push_back((*it).get());
//            for (unsigned i=0;i<node_to_delete.size();i++) {
////                onEndRemoveChild(getSofaObject().get(),node_to_delete[i]);
//                getSofaObject()->removeChild(node_to_delete[i]);
//            }
//        }

        sofa::simulation::Node * parent = dynamic_cast<sofa::simulation::Node *>(getSofaObject()->getFirstParent());
        if (parent) parent->removeChild(getSofaObject());
    }


    inline void save_object(core::helper::TreeElement::SPtr component) override {
        if (m_dynamic) return;
        core::TaskNode::save_object(component);
    }

    inline void save_connection(core::helper::TreeElement::SPtr component) override {
        if (m_dynamic) return;
        core::TaskNode::save_connection(component);
    }

    void setSofaId() {
        if (getSofaObject()->getName() != getName())
            setName(getSofaObject()->getName());

        if (getSofaObject()->getContext() == NULL) {
            setId((size_t) this);
        } else {
            std::string path = getSofaObject()->getPathName();
            std::size_t id = std::hash<std::string>{}(path);
            setId(id);
        }
    }

    sofa::simulation::Node::SPtr getSofaObject() { return m_root; }

    void onEndAddChild(sofa::simulation::Node *parent, sofa::simulation::Node *child);

    void onEndAddObject(sofa::simulation::Node */*parent*/, sofa::core::objectmodel::BaseObject * child);

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child);

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object);

    virtual bool isDynamic() {
        return m_dynamic;
    }

    void setRoot(sofa::simulation::Node::SPtr r) {
        m_root = r;
        m_root->addListener(this);

        for (unsigned i=0;i<m_root->object.size();i++) {
            onEndAddObject(m_root.get(),m_root->object[i].get());
        }

        for (unsigned i=0;i<m_root->child.size();i++) {
            onEndAddChild(m_root.get(),m_root->child[i].get());
        }
    }

private:
    sofa::simulation::Node::SPtr m_root;
    sofa::core::objectmodel::DataCallback m_nameCallback;

    bool m_dynamic;
};

}
