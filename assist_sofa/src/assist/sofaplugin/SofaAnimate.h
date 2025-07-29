#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/graph/DAGSimulation.h>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class SofaAnimate : public core::TaskNode {
public:

    DataLinkOut<SofaRootAccessor> d_simulation;
    Params<double> d_freq;

    SofaAnimate()
    : d_simulation(initLink(&d_simulation, "root","Simulation data"))
    , d_freq(initParams(&d_freq, 0.0,"freq","Ellapsed time between sofa updates"))
    {
        installTask("animate", std::bind(&SofaAnimate::animate,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        ;

        d_freq.signal_modification.add_callback([this](core::TaskEvent_Modification*){
            if (d_simulation.isConnected()) {
                d_simulation.beginEdit().animate(d_freq.getValue());
                d_simulation.endEdit();
            }
        });
    }

    void animate(core::TaskEvent*) {
        d_simulation.beginEdit().animate(d_freq.getValue());
        d_simulation.endEdit();
    }

};


class SofaStep : public core::TaskNode {
public:

    SignalIn<TaskEvent_Any> d_signal;
    DataLinkOut<sofaplugin::SofaRootAccessor> d_simulation;
    Params<unsigned int> d_nbSteps;

    SofaStep()
    : d_signal(initSignal(&d_signal, "signal","Simulation data"))
    , d_simulation(initLink(&d_simulation, "root","Simulation data"))
    , d_nbSteps(initParams(&d_nbSteps, (unsigned) 1, "steps","Number of performed simulation steps"))
    {
        installTask("execute", std::bind(&SofaStep::execute,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addInputs(core::TaskInput_OnSignal::create({&d_signal}))
        ;
    }

    void execute(core::TaskEvent *) {
        for (unsigned i=0;i<d_nbSteps.getValue();i++)
            d_simulation.getValue().step();
    }

};


}
