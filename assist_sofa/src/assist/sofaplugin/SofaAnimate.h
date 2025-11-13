#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/graph/DAGSimulation.h>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class SofaAnimate : public core::TaskNode {
public:
    core::DataLinkOut<SofaRootAccessor> d_simulation;
    core::Params<double> d_freq;

    // -----------------------------------------------
    // Internal Task
    // -----------------------------------------------
    class Task_Animate : public core::LocalTask<SofaAnimate>,
                         public core::TaskRequirement<core::TaskRequirement_Connected>,
                         public core::TaskInput<core::TaskInput_OnTaskValidation> {
    public:
        Task_Animate(const core::BaseInitTask& init) : LocalTaskType(init) {}

        void on_validation(core::TaskEvent_TaskValidation* ) override {
            m_owner->d_simulation.beginEdit().animate(m_owner->d_freq.getValue());
            m_owner->d_simulation.endEdit();
        }
    };

    Task_Animate m_task;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaAnimate()
        : d_simulation(_init("root", "Simulation data"))
        , d_freq(_init(0.0, "freq", "Elapsed time between Sofa updates"))
        , m_task(_init("animate", "Animate the Sofa simulation for the elapsed time"))
    {
        m_task.addRequirementsConnected({&d_simulation});

        // Add callback to frequency changes
        d_freq.add_callback([this]() {
            if (d_simulation.isConnected()) {
                d_simulation.beginEdit().animate(d_freq.getValue());
                d_simulation.endEdit();
            }
        });
    }

    // -----------------------------------------------
    // Description
    // -----------------------------------------------
    const char * getHelp() const override {
        return R"md(
Animates the Sofa simulation using the current frequency parameter.

**Inputs**
- `freq`: Time step for simulation update.

**Outputs**
- `root`: The Sofa simulation accessor.
)md";
    }
};


class SofaStep : public core::TaskNode {
public:
    core::DataLinkOut<SofaRootAccessor> d_simulation;
    core::Params<unsigned int> d_nbSteps;

    // -----------------------------------------------
    // Internal Task
    // -----------------------------------------------
    class Task_Execute : public core::LocalTask<SofaStep>,
                         public core::TaskRequirement<core::TaskRequirement_Connected>,
                         public core::TaskInput<core::TaskInput_OnAnySignal> {
    public:
        Task_Execute(const core::BaseInitTask& init) : LocalTaskType(init) {}

        void on_any_signal() override {
            for (unsigned i = 0; i < m_owner->d_nbSteps.getValue(); ++i)
                m_owner->d_simulation.getValue().step();
        }
    };

    Task_Execute m_task;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaStep()
        : d_simulation(_init("root", "Simulation data"))
        , d_nbSteps(_init((unsigned) 1, "steps", "Number of performed simulation steps"))
        , m_task(_init("execute", "Perform simulation steps when signal is received"))
    {
        m_task.addRequirementsConnected({&d_simulation});
    }

    // -----------------------------------------------
    // Description
    // -----------------------------------------------
    const char * getHelp() const override {
        return R"md(
Performs one or more steps of the Sofa simulation in response to a signal.

**Inputs**
- `steps`: Number of simulation steps to perform.

**Outputs**
- `root`: The Sofa simulation accessor.
)md";
    }
};

}
