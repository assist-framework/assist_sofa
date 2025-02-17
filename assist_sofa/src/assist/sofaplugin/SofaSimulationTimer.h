#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/Vec.h>
#include <assist/core/model/TaskEvent.h>



namespace assist::sofaplugin {

class ExtractEvent : public core::TaskEvent {};
class ExportEvent : public core::TaskEvent {};


class SofaSimulationTimer : public core::TaskNode {
public:

    typedef assist::core::helper::AdvancedTimer AdvancedTimer;

    core::DataLinkIn<unsigned int> d_timeStep;
    core::Params<Vec2u> p_stepRange;
    core::DataOut<unsigned> d_stepMin;
    core::DataOut<unsigned> d_stepMax;

    SignalOut<ExtractEvent> ev_extractData;
    SignalOut<ExportEvent> ev_exportData;


    SofaSimulationTimer()
    : d_timeStep(initLink(&d_timeStep, "timeStep","Time step of the simulation"))
    , p_stepRange(initParams(&p_stepRange, "stepRange","Simulation step range data"))
    , d_stepMin(initDataOut(&d_stepMin, "stepMin","Min step data"))
    , d_stepMax(initDataOut(&d_stepMax, "stepMax","Max step data"))
    , ev_extractData(initSignal(&ev_extractData, "extractData","Signal to recover data from the simulation"))
    , ev_exportData(initSignal(&ev_exportData, "exportData","Signal to export data after its recovery"))
    {
        installTask("changeTimerActivity", std::bind(&SofaSimulationTimer::changeTimerActivity,this))
        .addRequirements(core::TaskRequirement_Connected::create({&d_timeStep}))
        .addInputs(core::TaskInput_OnModification::create({&d_timeStep}))
        ;

        installTask("checkOrder", std::bind(&SofaSimulationTimer::checkOrder,this))
        .addInputs(core::TaskInput_OnModification::create({&p_stepRange}))
        ;

        assist::core::helper::AdvancedTimer::activateTimer();

        const auto & it = assist::core::helper::AdvancedTimer::getRecordsMap().begin();
        if (it == assist::core::helper::AdvancedTimer::getRecordsMap().cend()) return;

        const assist::core::helper::AdvancedTimer::TimerRecord & records = it->second;
        records.desactivate();
        m_activationState = 0;
    }

    void checkOrder() {
//        std::cout << "inside checkOrder" << std::endl;
        Vec2u stepRange = p_stepRange.getValue();

//        std::cout << "stepRange : " << stepRange << std::endl;

        if (stepRange.size() < 2) {
            m_validRange = false;
            d_stepMin.setValue(0);
            d_stepMax.setValue(0);
            return;
        }

        m_min = stepRange[0];
        m_max = stepRange[1];

        if (m_min == m_max) {
            m_validRange = false;
            d_stepMin.setValue(m_min);
            d_stepMax.setValue(m_max);
            return;
        }

        if (m_min > m_max) {
            unsigned max = m_min;
            unsigned min = m_max;

            m_min = min;
            m_max = max;
        }

        m_validRange = true;
        d_stepMin.setValue(m_min);
        d_stepMax.setValue(m_max);
        return;
    }


    void changeTimerActivity() {
//        std::cout << "inside changeTimerActivity" << std::endl;
        if (!m_validRange) return;

        unsigned int timeStep = d_timeStep.getValue();

//        std::cout << "m_min : " << m_min << "    m_max : " << m_max << std::endl;
//        std::cout << "m_activationState : " << m_activationState << "     timeStep : " << timeStep << std::endl;

        if ((timeStep >= m_min) && (timeStep <= m_max)) {
            if (m_activationState == 0) {
//                const auto & it = assist::core::helper::AdvancedTimer::getRecordsMap().begin();
//                if (it == assist::core::helper::AdvancedTimer::getRecordsMap().cend()) return;

                for (auto it = assist::core::helper::AdvancedTimer::getRecordsMap().begin();
                          it != assist::core::helper::AdvancedTimer::getRecordsMap().end();
                          it ++) {
                    const assist::core::helper::AdvancedTimer::TimerRecord & records = it->second;
                    records.activate();
                    m_activationState = 1;
                }

            }
        }


        else if ((timeStep<m_min) || (timeStep>m_max)) {
            if (m_activationState == 1) {
//                const auto & it = assist::core::helper::AdvancedTimer::getRecordsMap().begin();
//                if (it == assist::core::helper::AdvancedTimer::getRecordsMap().cend()) return;

                for (auto it = assist::core::helper::AdvancedTimer::getRecordsMap().begin();
                          it != assist::core::helper::AdvancedTimer::getRecordsMap().end();
                          it ++) {
                    const assist::core::helper::AdvancedTimer::TimerRecord & records = it->second;
                    records.desactivate();
                    m_activationState = 0;
                    ev_exportData.notify_event();
                }

            }
        }

        if (m_activationState) {
            ev_extractData.notify_event();
        }
    }




private:
    unsigned m_activationState;
    bool m_validRange;
    unsigned int m_min;
    unsigned int m_max;
};

}
