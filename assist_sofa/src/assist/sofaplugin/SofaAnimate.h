//#pragma once

//#include <sofa/core/objectmodel/BaseObject.h>
//#include <sofa/simulation/graph/DAGSimulation.h>

//#include <assist/core/model/nodes/TaskNode.h>
//#include <assist/core/model/TaskPolicy.h>
//#include <assist/sofaplugin/SofaSimulation.h>
//#include <assist/core/helper/Scheduler.h>
//#include <assist/core/components/RTScheduler.h>
//#include <assist/sofaplugin/SofaRoot.h>

//namespace assist::sofaplugin {

//class SofaAnimate : public core::TaskNode {
//public:

//    SignalIn<TaskEvent_Any> d_signal;
//    DataLinkOut<sofaplugin::SofaRoot::SofaRootAccessor> d_simulation;
//    DataOut<unsigned int> d_nbSteps;

//    SofaAnimate()
//    : d_signal(initSignal(&d_signal, "signal","Simulation data"))
//    , d_simulation(initLink(&d_simulation, "root","Simulation data"))
//    , d_nbSteps(initDataOut(&d_nbSteps, "steps","Number of performed simulation steps"))
//    {
//        d_nbSteps.addFlag(core::BaseParameter::NO_SAVE);

//        installTask("execute", std::bind(&SofaAnimate::execute,this,std::placeholders::_1))
//        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
//        .addInputs(core::TaskInput_OnSignal::create({&d_signal}))
//        ;
//    }

//    ~SofaAnimate() {
//        stop();
//    }

//    void init() {
//        d_nbSteps.setValue(0);
//    }

//    void execute(core::TaskEvent *) {
//        step();
//    }

//    void animate() {
//        if (! d_simulation.isConnected()) return;

//        if (core::helper::Scheduler::hasSchedulingData(d_simulation.getValue().getRoot())) return;

//        core::helper::Scheduler::addScheduler(d_simulation.getValue().getRoot(), "SofaAnimate", std::bind(&SofaAnimate::step,this), 0);
//    }

//    void step() {
//        if (! d_simulation.isConnected()) return;

//        sofa::simulation::node::animate(d_simulation.getValue().getRoot(),
//                                        d_simulation.getValue().getRoot()->getDt());

//        unsigned int nbSteps = d_nbSteps.getValue();
//        d_nbSteps.setValue(nbSteps + 1);
//        d_simulation.endEdit();
//    }

//    void stop() {
//        if (! d_simulation.isConnected()) return;

//        core::helper::Scheduler::removeScheduler(d_simulation.getValue().getRoot());
//    }

//};

//}
