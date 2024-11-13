#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/BaseLink.h>
#include <sofa/core/objectmodel/Data.h>
#include <sofa/component/statecontainer/MechanicalObject.h>
#include <sofa/simulation/AnimateBeginEvent.h>
#include <sofa/simulation/CollisionEndEvent.h>


namespace assist::sofaplugin {

template <class DataTypes>
class CopyJacobian : public sofa::core::objectmodel::BaseObject {
public:

    typedef sofa::core::objectmodel::BaseLink BaseLink;
    typedef sofa::core::objectmodel::Event Event;
    typedef typename sofa::component::statecontainer::MechanicalObject<DataTypes> MechanicalObject;
    typedef typename DataTypes::MatrixDeriv MatrixDeriv;
    typedef typename DataTypes::Deriv Deriv;

    SOFA_CLASS(SOFA_TEMPLATE(CopyJacobian,DataTypes), sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::Data<MatrixDeriv> l_stateIn;
    sofa::core::objectmodel::Data<MatrixDeriv> l_stateOut;
    sofa::core::objectmodel::Data<int> d_steps;


    CopyJacobian()
    : l_stateIn(this->initData(&l_stateIn,"stateIn","link to input Mechanical State"))
    , l_stateOut(this->initData(&l_stateOut,"stateOut","link to output Mechanical State"))
    , d_steps(this->initData(&d_steps, 1, "steps","Number of time steps before new constraint Jacobian copy"))
    {
        m_count = 0;
        this->f_listening.setValue(true);
    }

    void handleEvent(Event *ev) override {
        if (dynamic_cast<sofa::simulation::AnimateBeginEvent*>(ev)) {
            m_count ++;
            std::cout << "AnimateBeginEvent" << std::endl;
        }


        if (dynamic_cast<sofa::simulation::CollisionEndEvent*>(ev)) {
            std::cout << "CollisionEndEvent" << std::endl;
            unsigned int steps = d_steps.getValue();

            if (m_count >= steps) {
                m_currentJacobian.clear();
                m_currentJacobian = l_stateIn.getValue();
                m_count = 0;
            }

            auto & cstOut = * l_stateOut.beginEdit();
            cstOut.clear();

            for (auto rowIt=m_currentJacobian.begin(); rowIt!=m_currentJacobian.end(); rowIt++) {
                const int cid = rowIt.index();
                typename DataTypes::MatrixDeriv::RowIterator outRowIterator = cstOut.writeLine(cid);

                for (auto colIt = rowIt.begin(); colIt != rowIt.end(); ++colIt) {
                    const unsigned int dof = colIt.index();
                    const Deriv n = colIt.val();

                    outRowIterator.setCol(dof, n);
                }
            }
            std::cout << "INPUT Jacobian : " << l_stateIn.getValue() << std::endl;
            std::cout << "Jacobian from state : " << l_stateOut.getValue() << std::endl;
            /*cMatrix*/l_stateOut.endEdit();
        }
    }


protected:
    unsigned int m_count;
    MatrixDeriv m_currentJacobian;

};

}
