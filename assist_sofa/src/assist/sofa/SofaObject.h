#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <assist/sofa/SofaRoot.h>
#include <assist/sofa/SofaDataWrapper.h>
#include <assist/core/model/TaskNode.h>

namespace assist::sofaplugin {

class SofaObject : public core::TaskNode {
public:

    DataLinkInOut<BaseDataSofaContext> d_root;

    SofaObject(sofa::core::objectmodel::BaseObject::SPtr obj)
    : d_root(initLink(&d_root,"SofaObject","root of sofa"))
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


//        core::TaskInput_OnModification::SPtr input = core::TaskInput_OnModification::create({});
//        installTask("PARAMCALLBACK",[this](core::TaskEvent*){
//            std::cout << "PARAMCALLBACK" << std::endl;
//        })
//        .addInputs(input)
//        ;

        d_name.addCallback([=]() {
            m_object->setName(d_name.getValue());
        });

        for (auto it=m_object->getDataFields().cbegin();it!=m_object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * data = (*it);

            core::BaseParameter::BaseInitParams initParam(data->getName(), data->getHelp(), this);
            core::BaseParameter::SPtr param(new SofaParam(initParam,data));
            m_sofa_params.insert(param);

            core::BaseDataLinkContainer::InitLink initLink(data->getName(), data->getHelp(), this);

            core::BaseDataLinkContainer::SPtr dataout(new SofaDataOut(initLink,data));
            m_sofa_params_out.insert(dataout);

            core::BaseDataLinkIn::SPtr datain(new SofaDataLinkIn(initLink,data));
            m_sofa_params_in.insert(datain);


//            input->addInput(param.get());
        }
    }

    sofa::core::objectmodel::BaseObject::SPtr getSofaObject() {
        return m_object;
    }

private:
    sofa::core::objectmodel::BaseObject::SPtr m_object;
    std::set<core::BaseParameter::SPtr> m_sofa_params;
    std::set<core::BaseDataLinkContainer::SPtr> m_sofa_params_out;
    std::set<core::BaseDataLinkIn::SPtr> m_sofa_params_in;
};

}
