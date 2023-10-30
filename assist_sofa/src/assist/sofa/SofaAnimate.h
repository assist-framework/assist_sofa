#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <assist/core/model/TaskNode.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/graph/DAGNode.h>

#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/core/type/FileName.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/sofa/task/SofaBaseAnimate.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

class SofaAnimate : public core::TaskNode {
public:

    core::Signal d_signal;
    core::DataLinkOut<SofaRoot> d_simulation;

    SofaAnimate()
    : d_signal(initLink(&d_signal, "signal","Simulation data"))
    , d_simulation(initLink(&d_simulation, "root","Simulation data"))
    {
        installTask("execute", std::bind(&SofaAnimate::execute,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation,&d_signal}))
        .addInputs(core::TaskInput_OnModification::create({&d_signal}))
        ;
    }

    virtual void execute(core::TaskEvent *) {
        sofa::simulation::getSimulation()->animate(d_simulation.getValue().getRoot().get(),
                                                   d_simulation.getValue().getRoot()->getDt());
	}

};

}
