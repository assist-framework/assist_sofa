#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

namespace assist::sofaplugin {

class DataSofaContext {
public:
    inline friend std::istream& operator >> ( std::istream& in, DataSofaContext& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const DataSofaContext& ) { return out; }

    DataSofaContext() {}

    sofa::core::objectmodel::BaseContext * m_context;
};


class SofaRoot : public DataSofaSimulation {
public:



//    DataOut<DataSofaSimulation> d_root;

    SofaRoot()
//    : d_root(initData(&d_root,"root","root of sofa"))
    {
        sofa::core::objectmodel::BaseObjectDescription desc;
        m_root = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        sofa::simulation::getSimulation()->init(m_root.get());

//        d_root.beginEdit().setRoot(m_root);
//        d_root.endEdit();
    }
private:
    sofa::simulation::graph::DAGNode::SPtr m_root;

};


class SofaContext : public core::TaskNode {
public:


    DataLinkIn<DataSofaSimulation> d_root;

    SofaContext()
    : d_root(initLink(&d_root,"root","root of sofa")){

        sofa::core::objectmodel::BaseObjectDescription desc;
        desc.setAttribute("name","context");
        m_node = sofa::simulation::graph::DAGNode::create(NULL,&desc);

        installTask("Connection",[this](core::TaskEvent*){
            std::cout << "Connection" << std::endl;
////            std::cout << d_root.getValuePtr() << std::endl;
        })
        .addRequirements(core::TaskRequirement_Connected::create({&d_root}))
//        .addInputs(core::TaskInput_OnConnection::create({&d_root}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        ;


        installTask("Disconnection",[this](core::TaskEvent*){
            std::cout << "Disconnection" << std::endl;
        })
//        .addRequirements(core::TaskRequirement_Connected::create({&d_root}))
        .addInputs(core::TaskInput_OnDisconnection::create({&d_root}))
//        .addInputs(core::TaskInput_OnTaskInvalidation::create())
        ;
    }

private:
    sofa::simulation::graph::DAGNode::SPtr m_node;
};

}
