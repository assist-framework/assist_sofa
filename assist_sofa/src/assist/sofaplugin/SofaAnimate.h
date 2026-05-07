#pragma once

#include <sofa/core/objectmodel/BaseComponent.h>
#include <sofa/simulation/graph/DAGSimulation.h>

#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/type/DataListOption.h>

namespace assist::sofaplugin {

class SofaAnimate : public core::SimpleTaskNode
                  , public core::TaskRequirement_Connected
                  , public core::TaskInput_OnTaskValidation {
public:
    core::DataLinkOut<SofaRoot::SofaRootAccessor> d_simulation;
    core::Params<double> d_freq;

    static const char * getDescription() {
        return R"md(
        Animates the Sofa simulation using the current frequency parameter.

        **Inputs**
        - `freq`: Time step for simulation update.

        **Outputs**
        - `root`: The Sofa simulation accessor.
        )md";
    }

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
    core::DataLinkOut<SofaRoot::SofaRootAccessor> d_simulation;
    core::Params<unsigned int> d_nbSteps;

    static const char * getDescription() {
        return R"md(
        Performs one or more steps of the Sofa simulation in response to a signal.

        **Inputs**
        - `steps`: Number of simulation steps to perform.

        **Outputs**
        - `root`: The Sofa simulation accessor.
        )md";
    }

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaStep()
        : core::TaskInput_OnAnySignal("signal","Signal running the task")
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



class SofaSignal : public core::SimpleTaskNode
                 , public core::TaskInput_OnSignal<SofaVisitorEvent> {
public:

    static const char * getDescription() {
        return R"md("Forward visitor through signal on specific visitor")md";
    }

    SignalOut<SofaVisitorEvent> d_signal;
    Params<core::ListOption<std::string> > d_seen_visitors;
    Params<bool> d_listen_before;
    Params<bool> d_listen_after;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaSignal()
    : core::TaskInput_OnSignal<SofaVisitorEvent>("signal","Signal from sofanode")
    , d_signal(_init("fwd","Forward specific visitor based on the name of the visitor"))
    , d_seen_visitors(_init("visitors","Seen visitors in list"))
    , d_listen_before(_init(false,"before","Run the signal before the visitor"))
    , d_listen_after(_init(true,"after","Run the signal after the visitor"))
    {}

    void addUnique(const std::string & str, std::vector<std::string> & list) {
        for (unsigned i=0;i<list.size();i++) {
            if (str == list[i]) return;
        }
        list.push_back(str);
    }

    void on_signal(SofaVisitorEvent * v) override {
        auto visitor_name = core::helper::NameDecoder::decodeFullName(typeid(*v->m_action));
        core::ListOption<std::string> & l = d_seen_visitors.beginEdit();
        addUnique(visitor_name,l.getVector());
        d_seen_visitors.endEdit();

        if ((d_listen_before.getValue() && v->m_type == SofaVisitorEvent::EVENT_START) ||
            (d_listen_after.getValue() && v->m_type == SofaVisitorEvent::EVENT_END)) {
            if (d_seen_visitors.getValue().getSelected() && (visitor_name == *d_seen_visitors.getValue().getSelected()))
                d_signal.notify(v);
        }

    }
};


}
