#pragma once

#include <algorithm>
#include <chrono>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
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
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <filesystem>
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
    explicit SofaStepCompletedEvent(double stepDt = 0.0)
        : dt(stepDt) {}

    double dt = 0.0;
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

        sofa::simulation::Node * getSofa() const override { return m_root->getSofaObject(); }

        void stop() const { core::helper::Scheduler::removeScheduler(m_root); }

        double getFPS() const {
            auto data = assist::core::helper::Scheduler::getSchedulingData(m_root);
            return data->m_fps;
        }

        core::InternalSignal<sofaplugin::SofaVisitorEvent> * getVisitorSignal() const override { return &m_root->signal_visitor; }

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

        // SOFA has its own file repository and does not understand ASSIST's
        // virtual "Assets/" prefix. Keep the real roots for unprefixed paths,
        // and mount "Assets" via links inside the build/install tree only.
        // Never duplicate mesh data or create files in the source tree.
        namespace fs = std::filesystem;
        auto& dataRepository = sofa::helper::system::DataRepository;
        const fs::path libDir(assist::core::helper::PluginRepository::getLibDirPath());
        const auto mountsDir = libDir.parent_path() / "share" / "assist_sofa" / "asset_mounts";
        unsigned int mountIndex = 0;
        for (const auto& assetRoot : assist::core::helper::FileRepository::getSearchPaths()) {
            const auto& paths = dataRepository.getPaths();
            if (std::find(paths.begin(), paths.end(), assetRoot) == paths.end())
                dataRepository.addLastPath(assetRoot);

            if (libDir.empty()) continue;
            const auto mountDir = mountsDir / std::to_string(mountIndex++);
            const auto link = mountDir / "Assets";
            std::error_code ec;
            fs::create_directories(mountDir, ec);
            if (ec) continue; // Installed read-only: retain direct roots.

            // symlink_status reports a missing link as file_type::not_found and
            // may also set ENOENT. Treat that expected state as a request to
            // create the mount instead of abandoning it before the creation
            // branch. Several isolated scene workers can reach this code at
            // once, so accept a link created by another worker after our own
            // create_directory_symlink call reports file_exists.
            auto linkStatus = fs::symlink_status(link, ec);
            if (ec && linkStatus.type() != fs::file_type::not_found) continue;
            ec.clear();

            bool validMount = false;
            if (fs::is_symlink(linkStatus)) {
                validMount = fs::equivalent(link, assetRoot, ec);
                if (ec) validMount = false;
                ec.clear();
                if (!validMount) {
                    fs::remove(link, ec); // Remove only our outdated symlink.
                    if (ec) continue;
                    linkStatus = fs::file_status(fs::file_type::not_found);
                }
            }

            if (linkStatus.type() == fs::file_type::not_found) {
                fs::create_directory_symlink(assetRoot, link, ec);
                if (ec) ec.clear(); // A parallel worker may have won the race.
                const auto currentStatus = fs::symlink_status(link, ec);
                if (!ec && fs::is_symlink(currentStatus))
                    validMount = fs::equivalent(link, assetRoot, ec);
            }
            if (ec || !validMount) continue;
            const std::string mountPath = mountDir.string();
            const auto& currentPaths = dataRepository.getPaths();
            if (std::find(currentPaths.begin(), currentPaths.end(), mountPath) == currentPaths.end())
                dataRepository.addLastPath(mountPath);
        }
        m_tid = std::this_thread::get_id();
    }

    ~SofaRoot() override {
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
        executeSofaVisitorWithSignals(this, action, precomputedOrder, m_tid);
    }

    void init() override {
        sofa::simulation::node::initRoot(getSofaObject());
        // After AST deferred connections and SOFA initialization, discard
        // orphaned imports and preserve only actual external link directions.
        synchronizeRuntimeSofaProxies();
    }

    inline void step() {
        using AssistTimer = assist::core::helper::AdvancedTimer;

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
        const bool capture_sofa = sofa_ref.valid();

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
        signal_step_completed.notify_event(getDt());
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
    std::thread::id m_tid;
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
