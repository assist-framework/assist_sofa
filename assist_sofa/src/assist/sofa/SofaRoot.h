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

namespace assist::sofaplugin {

//class BaseDataSofaContext {
//public:

//    virtual sofa::simulation::graph::DAGNode::SPtr getRoot() const  = 0;

//};

class SofaRoot : public BaseDataSofaContext {
public:
    inline friend std::istream& operator >> ( std::istream& in, SofaRoot& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const SofaRoot& ) { return out; }

    SofaRoot() {
        sofa::core::objectmodel::BaseObjectDescription desc;
        m_node = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        desc.setAttribute("name","root");
        sofa::simulation::getSimulation()->init(m_node.get());
    }

    friend void operator<<(core::DataEvent_Init & init,SofaRoot & v) {
        core::BaseDataNode * node = init.getOwner();

        if (core::DataNode<SofaRoot> * dn = dynamic_cast<core::DataNode<SofaRoot>*>(node)) {
            v.m_node->setName(dn->d_name.getValue());
            dn->d_name.addCallback([v,dn]() {
                v.m_node->setName(dn->d_name.getValue());
            });
        }
    }

    sofa::simulation::Node::SPtr getRoot() const { return m_node; }

private:
    sofa::simulation::graph::DAGNode::SPtr m_node;
};

class DataSofaContext : public BaseDataSofaContext {
public:

    DataSofaContext() {
        sofa::core::objectmodel::BaseObjectDescription desc;
        desc.setAttribute("name","context");
        m_root = sofa::simulation::graph::DAGNode::create(NULL,&desc);
    }

    void setName(const std::string & str) { m_root->setName(str); }

    inline friend std::istream& operator >> ( std::istream& in, DataSofaContext& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const DataSofaContext& ) { return out; }

    sofa::simulation::Node::SPtr getRoot() const { return m_root; }

private:
    sofa::simulation::graph::DAGNode::SPtr m_root;
};

class SofaContext : public core::TaskNode {
public:
    typedef std::shared_ptr<SofaContext> SPtr;

    DataLinkIn<BaseDataSofaContext> d_root;
    DataOut<DataSofaContext> d_context;

    SofaContext()
    : d_root(initLink(&d_root,"root","root of sofa"))
    , d_context(initData(&d_context,"context","root of sofa")) {
        installTask("Connection",[this](core::TaskEvent*){
             d_root.getValue().getRoot()->addChild(d_context.getValue().getRoot());
        })
        .addRequirements(core::TaskRequirement_Connected::create({&d_root}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        ;

        installTask("Disconnection",[this](core::TaskEvent*){
            d_root.getValue().getRoot()->removeChild(d_context.getValue().getRoot());
        })
        .addInputs(core::TaskInput_OnDisconnection::create({&d_root}))
        ;

        d_name.addCallback([this](){
            d_context.beginEdit().setName(d_name.getValue());
        });
    }

    inline void save_object(core::helper::TreeElement::SPtr component) override {
        if (d_root.isConnected()) return;
        core::TaskNode::save_object(component);
    }

    inline void save_connection(core::helper::TreeElement::SPtr component) override {
        if (d_root.isConnected()) return;
        core::TaskNode::save_connection(component);
    }

    void load_object_as_sofa(core::helper::TreeElement::SPtr node) {
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "value") continue;
            else if (it->first == "id") {
                size_t id;
                std::stringstream ss(it->second);
                ss>>id;
                setId(id);
            } else setAttribute(it->first,it->second);
        }

        core::Context * ctx = core::Context::getRootContext();

        for (unsigned i=0;i<node->childs().size();i++) {
            core::helper::TreeElement::SPtr child = node->childs()[i];

            if (child->Value() == std::string("Node")) {
                assist::core::BaseObjectDescription arg;
                arg.className = "SofaContext";

                auto obj = core::TaskFactory::create(&arg);
                if (obj==NULL) {
                    std::cerr << "Cannot create sofa context" << std::endl;
                    continue;
                }

                sofaplugin::SofaContext::SPtr sofa = std::dynamic_pointer_cast<sofaplugin::SofaContext>(obj);
                if (sofa == NULL) {
                    std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                    continue;
                }

                ctx->addTask(sofa);
                sofa->d_root.connect(&d_context);
                sofa->load_object_as_sofa(child);
            } else {
                sofaplugin::SofaObject::SPtr sofa = sofaplugin::SofaObject::createSofaObject(child);
                if (sofa == NULL) continue;
                ctx->addTask(sofa);

                sofa->d_root.connect(&d_context);
            }
        }
    }

    void save_object_as_sofa(core::helper::TreeElement::SPtr node) {
        core::helper::TreeElement::SPtr component = core::helper::TreeElement::create("Node");
        component->setAttribute("name", getName());
        component->setAttribute("id",getId());

        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if ((*it).get() == this) continue;

            if (assist::sofaplugin::SofaObject::SPtr obj = std::dynamic_pointer_cast<assist::sofaplugin::SofaObject>(*it)) {
                if (!obj->d_root.isConnected()) continue;
                if (obj->d_root.getValue().getRoot() == this->d_context.getValue().getRoot())
                    obj->save_object_as_sofa(component);
            } else if (assist::sofaplugin::SofaContext::SPtr ctx = std::dynamic_pointer_cast<assist::sofaplugin::SofaContext>(*it)) {
                if (!ctx->d_root.isConnected()) continue;
                if (ctx->d_root.getValue().getRoot() == this->d_context.getValue().getRoot())
                    ctx->save_object_as_sofa(component);
            }
        }

        node->insertEndChild(component);
    }

};

}


namespace assist::core {

template<>
inline void DataNode<assist::sofaplugin::SofaRoot>::load_object(core::helper::TreeElement::SPtr e) {
    for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
        if (it->first == "classname") continue;
        else if (it->first == "template") continue;
        else if (it->first == "value") continue;
        else if (it->first == "id") {
            size_t id;
            std::stringstream ss(it->second);
            ss>>id;
            setId(id);
        } else setAttribute(it->first,it->second);
    }

    core::Context * ctx = Context::getRootContext();

    for (unsigned i=0;i<e->childs().size();i++) {
        core::helper::TreeElement::SPtr child = e->childs()[i];

        if (child->Value() == std::string("Node")) {
            assist::core::BaseObjectDescription arg;
            arg.className = "SofaContext";

            auto obj = core::TaskFactory::create(&arg);
            if (obj==NULL) {
                std::cerr << "Cannot create sofa context" << std::endl;
                continue;
            }

            sofaplugin::SofaContext::SPtr sofa = std::dynamic_pointer_cast<sofaplugin::SofaContext>(obj);
            if (sofa == NULL) {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }

            ctx->addTask(sofa);
            sofa->d_root.connect(this);
            sofa->load_object_as_sofa(child);
        } else {
            sofaplugin::SofaObject::SPtr sofa = sofaplugin::SofaObject::createSofaObject(child);
            if (sofa == NULL) continue;
            ctx->addTask(sofa);

            sofa->d_root.connect(this);
        }
    }

}

template<>
inline void DataNode<assist::sofaplugin::SofaRoot>::save_object(core::helper::TreeElement::SPtr node) {

    core::helper::TreeElement::SPtr component = core::helper::TreeElement::create("DataNode");
    component->setAttribute("classname", getClassName().c_str());
    component->setAttribute("name", getName());
    component->setAttribute("id",getId());

    for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
        if (assist::sofaplugin::SofaObject::SPtr obj = std::dynamic_pointer_cast<assist::sofaplugin::SofaObject>(*it)) {
            if (!obj->d_root.isConnected()) continue;
            if (obj->d_root.getValue().getRoot() == this->getValue().getRoot())
                obj->save_object_as_sofa(component);
        } else if (assist::sofaplugin::SofaContext::SPtr ctx = std::dynamic_pointer_cast<assist::sofaplugin::SofaContext>(*it)) {
            if (!ctx->d_root.isConnected()) continue;
            if (ctx->d_root.getValue().getRoot() == this->getValue().getRoot())
                ctx->save_object_as_sofa(component);
        }
    }

    node->insertEndChild(component);
}

}
