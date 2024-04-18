#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/graph/DAGSimulation.h>

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/components/RTScheduler.h>

namespace assist::sofaplugin {

class SofaAnimate : public core::TaskNode {
public:

    SignalIn<core::TaskEvent_Any> d_signal;
    DataLinkOut<BaseDataSofaContext> d_simulation;

    SofaAnimate()
    : d_signal(initLink(&d_signal, "signal","Simulation data"))
    , d_simulation(initLink(&d_simulation, "root","Simulation data"))
    {
        installTask("execute", std::bind(&SofaAnimate::execute,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addInputs(core::TaskInput_OnAnyEvent::create({&d_signal}))
        ;
    }

    ~SofaAnimate() {
        stop();
    }

    virtual void execute(core::TaskEvent *) {
        step();
    }

    void animate() {
        if (core::helper::Scheduler::hasSchedulingData(this)) return;

        core::helper::Scheduler::addScheduler(this, "SofaAnimate", std::bind(&SofaAnimate::step,this), 0);
    }

    void step() {
        if (! d_simulation.isConnected()) return;

        sofa::simulation::node::animate(d_simulation.getValue().getRoot(),
                                        d_simulation.getValue().getRoot()->getDt());
    }

    void stop() {
        core::helper::Scheduler::removeScheduler(this);
    }


};

}
