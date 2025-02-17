#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/Vec.h>


namespace assist::sofaplugin {


class DebugSofaToAssistVec3d : public core::TaskNode {
public:


    DataLinkIn<sofa::type::Vec3d> d_sofa_in;
    DataOut<assist::Vec3d> d_assist_out;

    DebugSofaToAssistVec3d()
    : d_sofa_in(initLink(&d_sofa_in, "sofa_in","Sofa Vec3d"))
    , d_assist_out(initDataOut(&d_assist_out, "assist_out","Assist Vec3d"))
    {
        d_assist_out.addFlag(core::BaseParameter::NO_SAVE);


        installTask("execute", std::bind(&DebugSofaToAssistVec3d::execute,this))
        .addRequirements(core::TaskRequirement_Connected::create({&d_sofa_in}))
        .addInputs(core::TaskInput_OnModification::create({&d_sofa_in}))
        ;
    }

    void execute() {
        auto sofa = d_sofa_in.getValue();
        d_assist_out.setValue(assist::Vec3d(sofa[0],sofa[1],sofa[2]));

    }

};

}
