#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <assist/sofa/task/SofaRoot.h>

namespace assist::sofaplugin {


class SofaObject : public core::TaskNode {
public:

    DataLinkIn<BaseDataSofaContext> d_root;

    SofaObject(sofa::core::objectmodel::BaseObject::SPtr obj)
    : d_root(initLink(&d_root,"root","root of sofa"))
    , m_object(obj)
    {
        installTask("Connection",[this](core::TaskEvent*){
             d_root.getValue().getRoot()->addObject(m_object);
        })
        .addRequirements(core::TaskRequirement_Connected::create({&d_root}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
//        .addInputs(core::TaskInput_OnConnection::create({&d_root}))
        ;

        installTask("Disconnection",[this](core::TaskEvent*){
            d_root.getValue().getRoot()->removeObject(m_object);
        })
        .addInputs(core::TaskInput_OnDisconnection::create({&d_root}))
        ;
    }


private:
    sofa::core::objectmodel::BaseObject::SPtr m_object;
};


}
