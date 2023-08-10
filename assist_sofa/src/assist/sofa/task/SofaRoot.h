#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

namespace assist::sofaplugin {

class BaseDataSofaContext {
public:

    virtual sofa::simulation::graph::DAGNode::SPtr getRoot() const  = 0;

};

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
                std::cout << "SET ROOT NAME TO " << dn->d_name.getValue()<< std::endl;
                v.m_node->setName(dn->d_name.getValue());
            });
        }
    }

    sofa::simulation::graph::DAGNode::SPtr getRoot() const {
        return m_node;
    }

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

    void setName(const std::string & str) {
        m_root->setName(str);
    }

    inline friend std::istream& operator >> ( std::istream& in, DataSofaContext& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const DataSofaContext& ) { return out; }

    sofa::simulation::graph::DAGNode::SPtr getRoot() const { return m_root; }

private:
    sofa::simulation::graph::DAGNode::SPtr m_root;
};



class SofaContext : public core::TaskNode {
public:


    DataLinkIn<BaseDataSofaContext> d_root;
    DataOut<DataSofaContext> d_context;

    SofaContext()
    : d_root(initLink(&d_root,"root","root of sofa"))
    , d_context(initData(&d_context,"context","root of sofa")) {
        installTask("Connection",[this](core::TaskEvent*){
             d_root.getValue().getRoot()->addChild(d_context.getValue().getRoot());
        })
        .addRequirements(core::TaskRequirement_Connected::create({&d_root}))
//        .addInputs(core::TaskInput_OnConnection::create({&d_root}))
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

private:

};

}
