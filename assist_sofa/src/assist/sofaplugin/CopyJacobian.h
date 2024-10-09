#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>


namespace assist::sofaplugin {

template <class DataTypes>
class CopyJacobian : public core::TaskNode {
public:

    typedef typename DataTypes::MatrixDeriv MatrixDeriv;
    typedef typename DataTypes::Deriv Deriv;

    DataLinkIn<MatrixDeriv> d_cst_in;
    DataOut<MatrixDeriv> d_cst_out;
    Params<unsigned int> d_steps;

    CopyJacobian()
    : d_cst_in(initLink(&d_cst_in, "cst_in","Input Constraint Jacobian"))
    , d_cst_out(initData(&d_cst_out, "cst_out","Output Constraint Jacobian"))
    , d_steps(initParams(&d_steps,(unsigned int) 1, "steps","Number of time steps before new constraint Jacobian copy"))
    {
        d_cst_out.addFlag(core::BaseParameter::NO_SAVE);

        m_count = 1;

        installTask("execute", std::bind(&CopyJacobian::execute,this))
        .addRequirements(core::TaskRequirement_Connected::create({&d_cst_in}))
        .addInputs(core::TaskInput_OnModification::create({&d_cst_in}))
        ;
    }

    void execute() {
        unsigned int steps = d_steps.getValue();

        if (m_count < steps) {
            m_count ++;
            return;
        }

        d_cst_out.beginEdit() = d_cst_in.getValue();
        d_cst_out.endEdit();
        m_count = 1;
    }


protected:
    unsigned int m_count;

};

}
