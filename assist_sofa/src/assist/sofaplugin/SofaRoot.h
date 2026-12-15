#pragma once

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/core/ObjectFactory.h>

#include <sofa/core/ExecParams.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseComponent.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/Simulation.h>
#include <sofa/simulation/SolveVisitor.h>
#include <sofa/helper/system/Locale.h>

#include <assist/core/model/BaseData.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/FileName.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/Signals.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaNodeCategory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <sofa/helper/AdvancedTimer.h>

namespace sofa::helper {

extern void setCurRecords(type::vector<Record>* ptr);

}

namespace assist::sofaplugin {

// Compatibility event fired after each completed SOFA animation step.
// The visitor is a marker only; it does not traverse the scene graph.
class SofaStepCompletedVisitor final : public sofa::simulation::Visitor {
public:
    SofaStepCompletedVisitor()
        : Visitor(sofa::core::ExecParams::defaultInstance()) {}
    const char * getClassName() const override { return "SofaStepCompletedVisitor"; }
};

// Dedicated post-step event. Unlike SofaVisitorEvent, this is not published
// while a SOFA visitor is traversing the scene: listeners run only after the
// complete SOFA animation step has returned.
struct SofaStepCompletedEvent {
    explicit SofaStepCompletedEvent(
        double stepDt = 0.0,
        sofa::simulation::Node * simulationRoot = nullptr)
        : dt(stepDt), root(simulationRoot) {}

    double dt = 0.0;
    sofa::simulation::Node * root = nullptr;
};



class SofaRoot : public virtual AssistSofaNodeWrapper,
                 public core::BlockNode,
                 public sofa::simulation::Node {
public:
    std::type_index getCategoryType() const override {
        return typeid(SofaNodeCategory);
    }
    typedef std::shared_ptr<SofaRoot> SPtr;
    typedef std::weak_ptr<SofaRoot> WPtr;

    static const char * getDescription() {
        return R"(* The `SofaRoot` component provides a bridge between the Assist framework
                         * and a SOFA simulation root node. It exposes access to the underlying
                         * SOFA scene, synchronizes names and state, and offers control utilities
                         * such as animation, stepping, and visitor execution. This component
                         * serves as the main entry point for integrating and managing SOFA
                         * simulations within an Assist graph.)";
    }

    class SofaRootAccessor : public SofaAccessor {
    public:

        SofaRootAccessor(sofaplugin::SofaRoot * r)
            : m_root(r) {}

        bool isAnimated() const {
            return core::helper::Scheduler::hasSchedulingData(m_root);
        }

        void animate(double freq) const {
            if (auto s = core::helper::Scheduler::getSchedulingData(m_root)) {
                s->m_desiredEllapsedTime = freq;
            } else {
                core::helper::Scheduler::addScheduler(m_root, "SofaAnimate", std::bind(&SofaRootAccessor::step,this), freq);
            }
        }

        void step() const { m_root->step(); }

        void markExplicitStepDriver() const { m_root->markExplicitStepDriver(); }

        sofa::simulation::Node * getSofa() const override { return m_root->getSofaObject(); }

        void stop() const { core::helper::Scheduler::removeScheduler(m_root); }

        double getFPS() const {
            auto data = assist::core::helper::Scheduler::getSchedulingData(m_root);
            return data->m_fps;
        }

        core::InternalSignal<sofaplugin::SofaVisitorEvent> * getVisitorSignal() const override { return &m_root->signal_visitor; }

        core::InternalSignal<sofaplugin::SofaStepCompletedEvent> * getStepCompletedSignal() const
        {
            return &m_root->signal_step_completed;
        }

    private:
        sofaplugin::SofaRoot * m_root;
    };

    Params<std::string> d_sofa_path;
    DataLinkInOut<SofaRootAccessor > d_accessor;
    core::InternalSignal<SofaVisitorEvent> signal_visitor;
    core::InternalSignal<SofaStepCompletedEvent> signal_step_completed;

    sofa::core::objectmodel::DataCallback c_callback;

    SofaRoot()
        : d_sofa_path(_init("sofa_path", "External path to search for sofa data"))
        , d_accessor(_init(SofaRootAccessor(this), "root", "Root accessor for Sofa node"))
        , signal_visitor(&d_accessor)
        , signal_step_completed(&d_accessor)
        , m_sofa_ownership(this)
    {
        d_name.add_callback([this](){
            if (d_name.getValue().getName() != name.getValue()) {
                name.setValue(d_name.getValue().getName());
            }
        });

        c_callback.addInput(&name);
        c_callback.addCallback([this](){
            if (d_name.getValue().getName() != name.getValue()) {
                d_name.beginEdit().update(name.getValue());
                d_name.endEdit();
            }
        });

        addListener(this);
        // initialize();

        // Native SOFA DataFileName values can reuse ASSIST's physical roots.
        // Virtual Assets/... values are resolved by the AST binding before
        // object creation; never emulate that prefix with an absolute symlink
        // inside the distributable runtime tree.
        auto& dataRepository = sofa::helper::system::DataRepository;
        for (const auto& assetRoot : assist::core::helper::FileRepository::getSearchPaths()) {
            const auto& paths = dataRepository.getPaths();
            if (std::find(paths.begin(), paths.end(), assetRoot) == paths.end())
                dataRepository.addLastPath(assetRoot);
        }
        m_tid = std::this_thread::get_id();
    }

    ~SofaRoot() override {
        clearExplicitStepDriverState();
        unwatchSofaSubtree(this);
        releaseSofaWrappers(this);
        // ASSIST owns SofaRoot through std::shared_ptr while SOFA uses
        // intrusive_ptr. Releasing the self-reference here recursively deletes
        // an object whose std::shared_ptr deleter is already running.
        // Detach the bridge reference; Python/SOFA transient references have
        // already released their own counts before graph destruction.
        m_sofa_ownership.detach();
        while (object.size()) { removeObject(object[0]); }
        while (child.size()) { removeChild(child[0]); }
    }

    const char * getName() const override {
        return d_name.getValue().getName().c_str();
    }

    void setName(const std::string & n) {
        d_name.beginEdit().update(n);
        d_name.endEdit();
    }

    // Source-backed @xml is independent of whether incremental AST saving is
    // enabled and of whether all SOFA plugins/components instantiated.
    void setOriginalSofaXmlSources(const std::vector<std::string>& sources) {
        m_originalSofaXmlSources = sources;
    }
    const std::vector<std::string>& originalSofaXmlSources() const {
        return m_originalSofaXmlSources;
    }

    sofa::simulation::Node * getSofaObject() const override { return (sofa::simulation::Node * ) this; }
    core::InternalSignal<SofaVisitorEvent> * getVisitorSignal() const override { return const_cast<core::InternalSignal<SofaVisitorEvent>*>(&signal_visitor); }

    void notifyVisitor(sofa::simulation::Visitor * action, SofaVisitorEvent::SOFA_TYPE type) override {
        notifySofaVisitor(signal_visitor, action, type);
    }

    void executeVisitor(sofa::simulation::Visitor* action, bool precomputedOrder=false ) override {
        const auto signalThread=s_active_step_root==this
            ? std::this_thread::get_id() : m_tid;
        executeSofaVisitorWithSignals(this, action, precomputedOrder, signalThread);
    }

    virtual bool participatesInStandaloneBenchmark() const { return true; }

    void markExplicitStepDriver();
    bool hasExplicitStepDriver() const;
    void clearExplicitStepDriverState();
    void registerStandaloneBenchmarkScheduler();

    void init() override {
        sofa::simulation::node::initRoot(getSofaObject());
        // After AST deferred connections and SOFA initialization, discard
        // orphaned imports and preserve only actual external link directions.
        synchronizeRuntimeSofaProxies();
        // Opt-in, per-step benchmark capture. It includes both the SOFA
        // animation and the Assist contact/solver response, but never scene
        // loading. Normal GUI and benchmark runs remain unprofiled.
        if (const char* stages = std::getenv("ASSIST_BENCHMARK_STAGES");
            stages && std::string_view(stages) != "off") {
            using Timer = core::helper::AdvancedTimer;
            Timer::activateTimer();
            Timer::CaptureConfig config;
            config.scope = Timer::CaptureScope::TimerSubtree;
            config.scope_timer = "BenchmarkStep";
            config.window = Timer::WindowMode::TriggerCalls;
            config.trigger_timer = "BenchmarkStep";
            config.trigger_calls = 1;
            config.history_capacity = 1;
            config.keep_timeline = false;
            Timer::configureCapture(std::this_thread::get_id(), config);
        }
        // The ordinary application may load a scene without an animation
        // scheduler (the constraint and solver catalogue contains such scenes).
        // Only an explicit, isolated N-step benchmark should animate them.
        if (participatesInStandaloneBenchmark() && !hasExplicitStepDriver() &&
            std::getenv("ASSIST_BENCHMARK_STEPS") &&
            !core::helper::Scheduler::hasSchedulingData(this)) {
            core::helper::Scheduler::addScheduler(this, "SofaBenchmark",
                [this] { step(); });
            registerStandaloneBenchmarkScheduler();
        }
    }

    inline void step() {
        // A SofaRoot may be created by the GUI thread and then advanced by a
        // ThreadRunner. Visitor notifications must follow the thread that is
        // executing this step, otherwise CollisionVisitor is silently hidden
        // from Assist's pre-free-motion detection pipeline.
        struct ScopedSignalThread {
            const SofaRoot * previous;
            explicit ScopedSignalThread(const SofaRoot * root)
                : previous(s_active_step_root) { s_active_step_root=root; }
            ~ScopedSignalThread() { s_active_step_root=previous; }
        } signalThread(this);
        using AssistTimer = assist::core::helper::AdvancedTimer;
        const auto benchmark_begin = std::chrono::steady_clock::now();
        const char* benchmark_stages = std::getenv("ASSIST_BENCHMARK_STAGES");
        auto benchmark_scope = participatesInStandaloneBenchmark() && benchmark_stages &&
            std::string_view(benchmark_stages) != "off"
            ? AssistTimer::stepBegin("BenchmarkStep") : AssistTimer::RecordRef{};

        // The SOFA profiler stores its records in a caller-provided buffer. Keep
        // one buffer per worker thread: this avoids allocations without sharing a
        // mutable trace between two concurrently animated SOFA scenes.
        thread_local sofa::type::vector<sofa::helper::Record> sofa_records;
        sofa_records.clear();

        // `Sofa` is an explicit Assist timer root. It is therefore usable as a
        // capture scope and, importantly, as an exact N-call trigger. The explicit
        // timestamps below ensure that conversion/replay overhead is NOT charged
        // to the SOFA simulation itself.
        const AssistTimer::Time_t assist_begin = AssistTimer::getTime();
        AssistTimer::RecordRef sofa_ref = AssistTimer::stepBeginAt("Sofa", assist_begin);
        // A depth-limited Assist capture can omit the Sofa child entirely.
        // Do not keep SOFA's separate recorder enabled in that case: its
        // timer ends may synchronize CUDA even though no child is reported.
        const bool capture_sofa = sofa_ref.valid() && !sofa_ref.isSuppressed();

        // Never leave SOFA pointing to an old buffer when profiling is disabled.
        // The pointer is intentionally valid only during node::animate().
        sofa::helper::setCurRecords(capture_sofa ? &sofa_records : nullptr);
        sofa::simulation::node::animate(this, getDt());
        const AssistTimer::Time_t assist_end = AssistTimer::getTime();
        sofa::helper::setCurRecords(nullptr);

        if (capture_sofa && !sofa_records.empty())
            replay_sofa_records(sofa_records, assist_begin, assist_end);

        // Close with the timestamp sampled immediately after animate(), not after
        // replay_sofa_records(): profiler conversion time is deliberately excluded.
        AssistTimer::stepEndAt(sofa_ref, assist_end);
        // Preserve the completion notification consumed by SofaSignal and
        // AnySignalSequencer in existing needle/constraint scenes.
        SofaStepCompletedVisitor completed;
        signal_visitor.notify_event(&completed, SofaVisitorEvent::EVENT_END);

        // Post-step Assist pipelines must start from this dedicated event, not
        // from the generic visitor stream. This boundary prevents a visitor
        // launched by the Assist graph (for example mapping propagation) from
        // recursively starting the same graph again.
        signal_step_completed.notify_event(SofaStepCompletedEvent{getDt(), this});
        const auto benchmark_end = std::chrono::steady_clock::now();
        if (benchmark_scope.valid()) {
            AssistTimer::stepEnd(benchmark_scope);
            if (const auto snapshot = AssistTimer::getLatestSnapshot(std::this_thread::get_id())) {
                if (std::string(std::getenv("ASSIST_BENCHMARK_STAGES")) != "values") {
                    for (const auto & timer : snapshot->timers)
                        std::cout << "ASSIST_STAGE step=" << (m_benchmark_count + 1)
                                  << " path=" << std::quoted(timer.path)
                                  << " ms=" << timer.total_ms << '\n';
                }
                for (const auto & value : snapshot->values)
                    std::cout << "ASSIST_VALUE step=" << (m_benchmark_count + 1)
                              << " path=" << std::quoted(value.path)
                              << " value=" << value.last << '\n';
            }
        }
        if (participatesInStandaloneBenchmark() && !m_benchmark_configured) {
            m_benchmark_configured = true;
            if (const char* requested = std::getenv("ASSIST_BENCHMARK_STEPS")) {
                char* end = nullptr;
                const unsigned long parsed = std::strtoul(requested, &end, 10);
                if (end != requested && *end == '\0' && parsed > 0 && parsed <= 100000)
                    m_benchmark_target = parsed;
            }
        }
        if (m_benchmark_target != 0) {
            // Read the optional warm-up without changing SofaRoot's layout:
            // separately built AST plugins construct and access this class.
            unsigned long benchmark_warmup = 0;
            if (const char* requested = std::getenv("ASSIST_BENCHMARK_WARMUP_STEPS")) {
                char* end = nullptr;
                const unsigned long parsed = std::strtoul(requested, &end, 10);
                if (end != requested && *end == '\0')
                    benchmark_warmup = std::min(parsed, m_benchmark_target - 1);
            }
            if (m_benchmark_count >= benchmark_warmup)
                m_benchmark_elapsed += benchmark_end - benchmark_begin;
            ++m_benchmark_count;
            // Snapshot extraction is deliberately outside the measured step.
            // Only explicit benchmark runs write a local position file.
            if (const char* path = std::getenv("ASSIST_BENCHMARK_POSITIONS_FILE")) {
                const char* configured = std::getenv("ASSIST_BENCHMARK_SAMPLE_EVERY");
                char* end = nullptr;
                const unsigned long every = configured ? std::strtoul(configured, &end, 10) : m_benchmark_target;
                if (*path && every > 0 && (!configured || (end != configured && *end == '\0')) &&
                    (m_benchmark_count % every == 0 || m_benchmark_count == m_benchmark_target)) {
                    std::ofstream output(path, std::ios::app);
                    output << std::setprecision(17);
                    for (auto* state : getTreeObjects<sofa::core::behavior::BaseMechanicalState>()) {
                        if (!state) continue;
                        using Index = sofa::core::behavior::BaseMechanicalState::Index;
                        for (Index i = 0; i < static_cast<Index>(state->getSize()); ++i)
                            output << "step=" << m_benchmark_count << ":" << getName() << "."
                                   << state->getPathName() << ".position#" << i << " "
                                   << state->getPX(i) << " " << state->getPY(i) << " "
                                   << state->getPZ(i) << '\n';
                    }
                }
            }
            if (m_benchmark_count == m_benchmark_target) {
                const double elapsed_ms = std::chrono::duration<double, std::milli>(m_benchmark_elapsed).count();
                std::cout << "ASSIST_BENCHMARK steps=" << m_benchmark_count
                          << " elapsed_ms=" << elapsed_ms
                          << " measured_steps=" << (m_benchmark_count - benchmark_warmup) << std::endl;
                // Stop requesting new SOFA steps before ending the process.
                // Async LDL workers may still be uploading their latest CUDA
                // factors; give them a short quiescent window before plugin
                // teardown shuts down the CUDA driver.
                core::helper::Scheduler::removeScheduler(this);
                bool all_roots_finished = true;
                if (auto* context = core::RootContext::getRootContext()) {
                    if (auto roots = context->getFastAccess<SofaRoot>()) {
                        for (auto* root : roots->get())
                            if (root && root->participatesInStandaloneBenchmark() &&
                                root->m_benchmark_count < m_benchmark_target)
                                all_roots_finished = false;
                    }
                }
                if (all_roots_finished) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    core::helper::Scheduler::stop();
                }
            }
        }
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
            .add(core::BlockNode::getConnectable())
            .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); });
    }

    Iterable<core::Connection> getConnections() const override;

    // SOFA boundary pins are derived from *live external connections*. Keep
    // them correct on every runtime link mutation, not only on AST save.
    void onConnectionStateChanged(core::BaseConnectable* endpoint) override;
    void synchronizeRuntimeSofaProxies();

    bool isChild(core::BaseConnectableOwner * o) override;

    // Mirror an editable group boundary: SOFA descendants can export pins,
    // while direct private SOFA data access remains available to plugins.
    bool isDynamicExport() override { return true; }

    core::ContainerContext * getContainerContext() const override { return core::BaseNode::getContainerContext(); }

private:
    bool m_benchmark_configured = false;
    unsigned long m_benchmark_target = 0;
    unsigned long m_benchmark_count = 0;
    std::chrono::steady_clock::duration m_benchmark_elapsed{};
    std::thread::id m_tid;
    inline static thread_local const SofaRoot * s_active_step_root=nullptr;
    sofa::simulation::Node::SPtr m_sofa_ownership;
    std::vector<std::string> m_originalSofaXmlSources;
    static const char * stable_sofa_timer_name(const std::string & name) {
        // AdvancedTimer's legacy raw record keeps a const char*. SOFA names are
        // created dynamically, so keep one stable copy for the lifetime of the
        // process. The replay itself happens after the timed section, therefore
        // this mutex has no effect on the measured SOFA cost.
        static std::set<std::string> names;
        static std::mutex names_mutex;
        std::lock_guard<std::mutex> lock(names_mutex);
        return names.insert(name).first->c_str();
    }

    static assist::core::helper::AdvancedTimer::Time_t sofa_record_time(
        long source_time,
        long source_origin,
        const assist::core::helper::AdvancedTimer::Time_t & assist_begin,
        const assist::core::helper::AdvancedTimer::Time_t & assist_end) {

        using AssistTimer = assist::core::helper::AdvancedTimer;

        // SOFA Record::time is expressed in microseconds. Do not mix its clock
        // epoch with std::chrono::steady_clock: only the relative delta is used.
        const long long delta_us = std::max<long long>(
            0,
            static_cast<long long>(source_time) - static_cast<long long>(source_origin));

        AssistTimer::Time_t result = assist_begin + std::chrono::microseconds(delta_us);

        // A different underlying clock implementation should never create an
        // impossible child event outside the measured animate() interval.
        if (result < assist_begin)
            result = assist_begin;
        if (result > assist_end)
            result = assist_end;
        return result;
    }

    static void replay_sofa_records(
        const sofa::type::vector<sofa::helper::Record> & sofa_records,
        const assist::core::helper::AdvancedTimer::Time_t & assist_begin,
        const assist::core::helper::AdvancedTimer::Time_t & assist_end) {

        using AssistTimer = assist::core::helper::AdvancedTimer;

        if (sofa_records.empty())
            return;

        // Relative clock conversion is intentional: the new Assist profiler uses
        // steady_clock, while SOFA owns its own timer clock/epoch.
        const long source_origin = sofa_records.front().time;

        struct OpenTimer {
            std::string name;
            AssistTimer::RecordRef ref;
        };
        std::vector<OpenTimer> open_timers;
        open_timers.reserve(32);

        for (const auto & sofa_record : sofa_records) {
            // SOFA value IDs and step IDs use different name registries.
            const std::string name =
                sofa_record.type == sofa::helper::Record::RVAL_SET
                    ? sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Val>::IdFactory::getName(sofa_record.id)
                    : sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Step>::IdFactory::getName(sofa_record.id);
            const char * stable_name = stable_sofa_timer_name(name);
            const AssistTimer::Time_t event_time =
                sofa_record_time(sofa_record.time, source_origin, assist_begin, assist_end);

            if (sofa_record.type == sofa::helper::Record::RSTEP_BEGIN) {
                OpenTimer timer;
                timer.name = name;
                timer.ref = AssistTimer::stepBeginAt(stable_name, event_time);
                open_timers.push_back(std::move(timer));
            }
            else if (sofa_record.type == sofa::helper::Record::RSTEP_END) {
                // SOFA traces are normally strictly nested. Search backwards as a
                // defensive measure because identical timer names can be nested.
                auto match = open_timers.end();
                for (auto it = open_timers.end(); it != open_timers.begin();) {
                    --it;
                    if (it->name == name) {
                        match = it;
                        break;
                    }
                }

                if (match != open_timers.end()) {
                    AssistTimer::stepEndAt(match->ref, event_time);
                    open_timers.erase(match);
                }
            }
            else if (sofa_record.type == sofa::helper::Record::RVAL_SET) {
                AssistTimer::valSetAt(stable_name, sofa_record.val, event_time);
            }
        }

        // A malformed/incomplete external trace must never leave an Assist timer
        // frame open, otherwise all subsequent hierarchy and self-time values are
        // corrupted. Close any residual SOFA frames at the animate() boundary.
        for (auto it = open_timers.rbegin(); it != open_timers.rend(); ++it)
            AssistTimer::stepEndAt(it->ref, assist_end);
    }

};


class SofaNodeWrapper : public virtual AssistSofaNodeWrapper, public virtual core::BaseNode {
public:

    class VisitorSignal : public core::InternalSignal<SofaVisitorEvent> {
    public:
        VisitorSignal(SofaNodeWrapper * wrapper, core::SignalContainer * owner)
        : core::InternalSignal<SofaVisitorEvent>(owner), m_wrapper(wrapper) {}
        void onInputConnected() override { m_wrapper->promote(); }
    private:
        SofaNodeWrapper * m_wrapper;
    };

    class SofaNodeAccessor : public SofaAccessor {
    public:
        SofaNodeAccessor(SofaNodeWrapper * wrapper) : m_wrapper(wrapper) {}
        sofa::simulation::Node * getSofa() const override { return m_wrapper->getSofaObject(); }
        core::InternalSignal<SofaVisitorEvent> * getVisitorSignal() const override { return &m_wrapper->signal_visitor; }
    private:
        SofaNodeWrapper * m_wrapper;
    };

    Params<SofaNodeAccessor> d_accessor;
    VisitorSignal signal_visitor;

    SofaNodeWrapper(sofa::simulation::Node * node)
        : d_accessor(_init(SofaNodeAccessor(this), "accessor", "Accessor to the SOFA node"))
        , signal_visitor(this, d_accessor.toConnectable())
        , m_node(node)
        , m_tid(std::this_thread::get_id())
    {}

    sofa::simulation::Node * getSofaObject() const override { return m_node; }
    void promote() { m_node = promoteSofaNode(m_node, this); }
    core::InternalSignal<SofaVisitorEvent> * getVisitorSignal() const override { return const_cast<VisitorSignal *>(&signal_visitor); }

    const char * getName() const override { return m_node->getName().c_str(); }

    void notifyVisitor(sofa::simulation::Visitor * action, SofaVisitorEvent::SOFA_TYPE type) override {
        notifySofaVisitor(signal_visitor, action, type);
    }

    void executeVisitor(sofa::simulation::Visitor * action, bool precomputedOrder=false) {
        executeSofaVisitorWithSignals(m_node, action, precomputedOrder, m_tid);
    }

    core::ContainerContext * getContainerContext() const override {
        auto * root = dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext());
        return root ? static_cast<core::ContainerContext*>(root) : nullptr;
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
            .addFilter(getSofaObject()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
            .add(getConnectableParams());
    }

private:
    sofa::simulation::Node * m_node;
    std::thread::id m_tid;
};


}
