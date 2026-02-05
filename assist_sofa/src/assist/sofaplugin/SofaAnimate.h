#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/graph/DAGSimulation.h>

#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class SofaAnimate : public core::SimpleTaskNode
                  , public core::TaskRequirement_Connected
                  , public core::TaskInput_OnTaskValidation {
public:
    core::DataLinkOut<SofaRootAccessor> d_simulation;
    core::Params<double> d_freq;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaAnimate()
        : d_simulation(_init("root", "Simulation data"))
        , d_freq(_init(0.0, "freq", "Elapsed time between Sofa updates"))
    {
        addRequirementsConnected({&d_simulation});

        // Add callback to frequency changes
        d_freq.add_callback([this]() {
            if (d_simulation.isConnected()) {
                d_simulation.beginEdit().animate(d_freq.getValue());
                d_simulation.endEdit();
            }
        });
    }

    void on_validation(core::TaskEvent_TaskValidation* ) override {
        d_simulation.beginEdit().animate(d_freq.getValue());
        d_simulation.endEdit();
    }
};


class SofaStep : public core::SimpleTaskNode
               , public core::TaskRequirement_Connected
               , public core::TaskInput_OnAnySignal {
public:
    core::DataLinkOut<SofaRootAccessor> d_simulation;
    core::Params<unsigned int> d_nbSteps;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaStep()
        : core::TaskInput_OnAnySignal(this, "signal","Signal running the task")
        , d_simulation(_init("root", "Simulation data"))
        , d_nbSteps(_init((unsigned) 1, "steps", "Number of performed simulation steps"))
    {
        addRequirementsConnected({&d_simulation});
    }

    void on_any_signal() override {
        for (unsigned i = 0; i < d_nbSteps.getValue(); ++i)
            d_simulation.getValue().step();
    }
};

}
