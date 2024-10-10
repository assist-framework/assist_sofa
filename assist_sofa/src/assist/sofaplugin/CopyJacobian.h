#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/model/TaskEvent.h>


namespace assist::sofaplugin {

template <class DataTypes>
class CopyJacobian : public core::TaskNode {
public:

    typedef typename DataTypes::MatrixDeriv MatrixDeriv;
    typedef typename DataTypes::Deriv Deriv;

    SignalIn<TaskEvent_Any> d_perform_copy;
    DataLinkIn<MatrixDeriv> d_cst_in;
    DataLinkIn<typename DataTypes::VecCoord> d_freePos;
    DataOut<MatrixDeriv> d_cst_out;
    Params<unsigned int> d_steps;

    CopyJacobian()
    : d_perform_copy(initSignal(&d_perform_copy, "perform_copy", "Signal to perform the copy of the matrix"))
    , d_cst_in(initLink(&d_cst_in, "cst_in","Input Constraint Jacobian"))
    , d_freePos(initLink(&d_freePos, "freePos","Input Free positions"))
    , d_cst_out(initData(&d_cst_out, "cst_out","Output Constraint Jacobian"))
    , d_steps(initParams(&d_steps,(unsigned int) 1, "steps","Number of time steps before new constraint Jacobian copy"))
    {
        d_cst_out.addFlag(core::BaseParameter::NO_SAVE);

        m_count = 1;

        installTask("execute", std::bind(&CopyJacobian::execute,this))
        .addRequirements(core::TaskRequirement_Connected::create({&d_cst_in/*,&d_freePos*/}))
//        .addInputs(core::TaskInput_OnModification::create({&d_cst_in}))
//        .addInputs(core::TaskInput_OnModification::create({&d_freePos}))
        .addInputs(core::TaskInput_OnSignal::create({&d_perform_copy}))
        ;
    }

    void execute() {
        unsigned int steps = d_steps.getValue();

        if (m_count < steps) {
            m_count ++;
//            std::cout << "Cst Jacobian Matrix : " << d_cst_out.getValue() << std::endl;
            return;
        }

//        d_cst_out.beginEdit() = d_cst_in.getValue();
        auto & cstOut = d_cst_out.beginEdit();
        cstOut.clear();
        cstOut = d_cst_in.getValue();
        d_cst_out.endEdit();
        m_count = 1;
    }


protected:
    unsigned int m_count;

};

}
