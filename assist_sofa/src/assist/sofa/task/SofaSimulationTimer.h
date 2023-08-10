#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/sofa/task/ToSofaData.h>
#include <assist/sofa/task/FromSofaData.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/Vec.h>



namespace assist::sofaplugin {

class SofaSimulationTimer : public core::TaskNode {
public:

    typedef assist::core::helper::AdvancedTimer AdvancedTimer;

    core::DataLinkInOut<core::DataRTScheduler> d_scheduler;
    core::DataLinkOut<DataSofaSimulation> d_simulation;
    core::Params<Vec2u> p_stepRange;


    SofaSimulationTimer()
    : d_scheduler(initLink(&d_scheduler, "scheduler","Scheduler data"))
    , d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , p_stepRange(initParams(&p_stepRange, "stepRange","Simulation step range data"))
    {


        installTask("changeTimerActivity", std::bind(&SofaSimulationTimer::changeTimerActivity,this,std::placeholders::_1))
        .addInputs(core::TaskInput_OnModification::create({&d_scheduler}))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation,&d_scheduler}))
        ;
		

        m_activationState = 0;
    }

    bool checkOrder() {
        if (p_stepRange.getValue()[0] > p_stepRange.getValue()[1]) {
            std::cerr << "The Param elements are in the wrong order, please correct it. Thx" << std::endl;
            return false;
        }
        return true;
    }

    SReal getTimeStep() {
        if (d_simulation.getValue().getRoot() == NULL) return -1.0;
        m_timeSimu = d_simulation.getValue().getRoot()->getTime();
        m_DtSimu = d_simulation.getValue().getRoot()->getDt();
        if (m_DtSimu == 0) return -1.0;

        return m_timeSimu * 1.0/m_DtSimu;
    }

    bool isAboveMin(SReal timeStep) {
        if(!checkOrder()) return false;
        if (timeStep<0) {
            std::cerr << "Incorrect timeStep" << std::endl;
            return false;
        }

        return (timeStep >= p_stepRange.getValue()[0]);
    }

    bool isAboveMax(SReal timeStep) {
        if(!checkOrder()) return false;
        if (timeStep<0) {
            std::cerr << "Incorrect timeStep Value" << std::endl;
            return false;
        }

        return (timeStep > p_stepRange.getValue()[1]);
    }

    void changeTimerActivity(core::TaskEvent *) {
        SReal timeStep = getTimeStep();

        if (isAboveMin(timeStep) && m_activationState==0) // m_activationState==0 --> The timer has not been activated yet by this component
        {
            AdvancedTimer::setFrequencyUpdate((p_stepRange.getValue()[1]-p_stepRange.getValue()[0]) * m_DtSimu * 1000 * 10);
            AdvancedTimer::save();
            AdvancedTimer::clear();
            AdvancedTimer::setActivate(true);
            AdvancedTimer::stepBegin(this->getName().c_str());

            m_activationState ++;
            std::cout << "m_activationState : " << m_activationState << std::endl;
        }
        else if (isAboveMax(timeStep) && m_activationState==1) // m_activationState==1 --> The timer has been activated once by this component
        {
            AdvancedTimer::setActivate(false);
            m_activationState ++;
            std::cout << "m_activationState : " << m_activationState << std::endl;
        }
    }



    core::LocalTask::SPtr m_task;

private:
    SReal m_timeSimu;
    SReal m_DtSimu;
    unsigned m_activationState;
};

}
