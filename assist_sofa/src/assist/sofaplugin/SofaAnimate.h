#pragma once

#include <sofa/core/objectmodel/BaseComponent.h>
#include <sofa/simulation/Simulation.h>
#include <sofa/simulation/UpdateMappingVisitor.h>
#include <sofa/simulation/mechanicalvisitor/MechanicalPropagateOnlyPositionAndVelocityVisitor.h>
#include <sofa/core/MechanicalParams.h>
#include <sofa/core/ExecParams.h>

#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/type/DataListOption.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cmath>
#include <mutex>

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
    core::SignalOut<int> ev_completed;

    std::uint64_t completedSteps() const { return m_completed_steps.load(std::memory_order_acquire); }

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
        , ev_completed(_init("completed", "Emitted after SOFA and its mappings have completed the requested steps"))
    {
        addRequirementsConnected({&d_simulation});
    }

    void on_any_signal() override {
        for (unsigned i = 0; i < d_nbSteps.getValue(); ++i)
            d_simulation.getValue().step();
        ev_completed.notify_event(0);
        m_completed_steps.fetch_add(d_nbSteps.getValue(), std::memory_order_release);
        m_completed_steps.notify_all();
    }

private:
    std::atomic<std::uint64_t> m_completed_steps{0};
};



class SofaUpdateMapping : public core::SimpleTaskNode,
                          public core::TaskRequirement_Connected,
                          public core::TaskInput_OnAnySignal {
public:
    static const char * getDescription() { return "Refresh SOFA mappings after an ASSIST mechanical correction"; }
    core::DataLinkOut<SofaRoot::SofaRootAccessor> d_simulation;
    core::Params<bool> p_start_at_children;

    SofaUpdateMapping()
        : core::TaskInput_OnAnySignal("signal", "Refresh SOFA mappings after external mechanical corrections")
        , d_simulation(_init("root", "SOFA scene root"))
        , p_start_at_children(_init(false, "start_at_children", "Refresh each root child without re-entering the root visitor signal"))
    {
        addRequirementsConnected({&d_simulation});
    }

    void on_any_signal() override {
        auto * root = d_simulation.getValue().getSofa();
        if (!root) return;
        const auto * params=sofa::core::ExecParams::defaultInstance();
        const sofa::core::MechanicalParams mechanicalParams(*params);
        const auto refresh = [&](sofa::simulation::Node * node) {
            sofa::simulation::mechanicalvisitor::MechanicalPropagateOnlyPositionAndVelocityVisitor(
                &mechanicalParams).execute(node);
            sofa::simulation::UpdateMappingVisitor(params).execute(node);
        };
        if (p_start_at_children.getValue()) {
            for (auto * child : root->getChildren())
                if (auto * node = dynamic_cast<sofa::simulation::Node *>(child))
                    refresh(node);
        } else {
            refresh(root);
        }
    }
};


// Passive elapsed-wall-time gate: never starts a clock or schedules callbacks.
class SofaVisitorThrottle {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    bool shouldForward(TimePoint now, double minIntervalMs) {
        if (!m_hasForwarded || !std::isfinite(minIntervalMs) || minIntervalMs <= 0.0 ||
            now - m_lastForward >= std::chrono::duration<double, std::milli>(minIntervalMs)) {
            m_hasForwarded = true;
            m_lastForward = now;
            return true;
        }
        return false;
    }

    void reset() { m_hasForwarded = false; }

private:
    bool m_hasForwarded = false;
    TimePoint m_lastForward{};
};

class SofaSignal : public core::SimpleTaskNode
                 , public core::TaskInput_OnSignal<SofaVisitorEvent> {
public:

    static const char * getDescription() {
        return R"md(
Forward only the selected SOFA visitor event, optionally rate-limited.
Connect `signal` to a SOFA node accessor (e.g. SofaRoot.root), select
`visitors`, and connect `fwd` to a downstream task. Use `after = true`
and `before = false` to forward only after the selected visitor finishes.

`min_interval_ms` is the minimum monotonic wall-clock interval between
forwarded events; zero disables the filter. Unselected visitors and rejected
events never update the timer. The component does not start, stop or advance SOFA.
        )md";
    }

    SignalOut<SofaVisitorEvent> d_signal;
    Params<core::ListOption<std::string> > d_seen_visitors;
    Params<bool> d_listen_before;
    Params<bool> d_listen_after;
    Params<double> p_min_interval_ms;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    SofaSignal()
    : core::TaskInput_OnSignal<SofaVisitorEvent>("signal","Signal from sofanode")
    , d_signal(_init("fwd","Forward specific visitor based on the name of the visitor"))
    , d_seen_visitors(_init("visitors","Seen visitors in list"))
    , d_listen_before(_init(false,"before","Run the signal before the visitor"))
    , d_listen_after(_init(true,"after","Run the signal after the visitor"))
    , p_min_interval_ms(_init(0.0, "min_interval_ms", "Minimum elapsed wall-clock milliseconds between forwarded visitor events (0 disables throttle)"))
    {}



    void on_signal(SofaVisitorEvent * v) override {
        auto visitor_name = core::helper::NameDecoder::decodeFullName(typeid(*v->m_action));

        d_seen_visitors.beginEdit().addUnique(visitor_name);
        d_seen_visitors.endEdit();

        if (d_listen_before.getValue() && v->m_type != SofaVisitorEvent::EVENT_START) return;
        if (d_listen_after.getValue() && v->m_type != SofaVisitorEvent::EVENT_END) return;

        const auto* selected = d_seen_visitors.getValue().getSelected();
        if (!selected || visitor_name != *selected) return;

        bool forward;
        {
            std::lock_guard<std::mutex> lock(m_throttleMutex);
            forward = m_throttle.shouldForward(SofaVisitorThrottle::Clock::now(), p_min_interval_ms.getValue());
        }
        if (forward)
            d_signal.notify(v);
    }

private:
    std::mutex m_throttleMutex;
    SofaVisitorThrottle m_throttle;
};


}
