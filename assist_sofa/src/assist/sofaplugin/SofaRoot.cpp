#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/core/model/Context.h>
#include <unordered_set>

namespace assist::sofaplugin {

namespace {
std::mutex explicit_step_driver_mutex;
std::unordered_set<const SofaRoot*> explicit_step_drivers;
std::unordered_set<const SofaRoot*> standalone_benchmark_schedulers;
}

void SofaRoot::markExplicitStepDriver() {
    bool remove_benchmark_scheduler = false;
    {
        std::lock_guard lock(explicit_step_driver_mutex);
        explicit_step_drivers.insert(this);
        remove_benchmark_scheduler = standalone_benchmark_schedulers.erase(this) != 0;
    }
    if (remove_benchmark_scheduler)
        core::helper::Scheduler::removeScheduler(this);
}

bool SofaRoot::hasExplicitStepDriver() const {
    std::lock_guard lock(explicit_step_driver_mutex);
    return explicit_step_drivers.find(this) != explicit_step_drivers.end();
}

void SofaRoot::clearExplicitStepDriverState() {
    std::lock_guard lock(explicit_step_driver_mutex);
    explicit_step_drivers.erase(this);
    standalone_benchmark_schedulers.erase(this);
}

void SofaRoot::registerStandaloneBenchmarkScheduler() {
    std::lock_guard lock(explicit_step_driver_mutex);
    standalone_benchmark_schedulers.insert(this);
}

bool SofaRoot::isChild(core::BaseConnectableOwner * o) {
    if (core::BlockNode::isChild(o)) return true;

    for (unsigned i=0;i<this->object.size();i++) {
       auto assist = toAssistObject(this->object[i].get());
       if (assist == NULL) continue;
       if (assist->isChild(o)) return true;
    }

    for (unsigned i=0;i<this->child.size();i++) {
       auto assist = toAssistNode(this->child[i].get());
       if (assist == NULL) continue;
       if (assist->isDetached()) continue;
       if (assist->isChild(o)) return true;
    }

    return false;
}

Iterable<core::Connection> SofaRoot::getConnections() const {
    // Reuse the normal block connections/proxies. SOFA children are not Assist
    // BaseNodes and therefore supply their own recursively collected links.
    auto result = core::makeMultiIterable<core::Connection>();
    result.add(core::BlockNode::getConnections());

    std::vector<core::Connection> connections;
    for (const auto& object : this->object) {
        if (auto* assist = toAssistObject(object.get()))
            assist->getConnections(connections);
    }
    for (const auto& child : this->child) {
        if (auto* assist = toAssistNode(child.get()))
            assist->getConnections(connections);
    }
    if (!connections.empty())
        result.addContainer(std::move(connections));
    return result;
}


void SofaRoot::onConnectionStateChanged(core::BaseConnectable* endpoint) {
    // The generic core delivers both endpoints after the graph was actually
    // mutated. Only SOFA data needs this special connection-derived policy;
    // normal block interfaces must retain their explicit runtime exports.
    auto* data = dynamic_cast<AssistSofaParamsWrapper*>(endpoint);
    if (!data) return;
    auto* owner = data->getConnectableOwner();
    if (!owner) return;
    bool belongsHere = owner == static_cast<core::BaseConnectableOwner*>(this);
    for (auto* ctx = owner->getContainerContext(); ctx && !belongsHere;
         ctx = ctx->getParent())
        belongsHere = ctx == static_cast<core::ContainerContext*>(this);
    if (belongsHere) synchronizeRuntimeSofaProxies();
}

void SofaRoot::synchronizeRuntimeSofaProxies() {
    // Reconstruct the required public directions from real links, never from
    // a stale proxy's presence. A SOFA field can be a consumer, a producer,
    // both, or neither. External means crossing *this* SofaRoot boundary.
    const auto inside = [this](core::BaseConnectableOwner* owner) {
        if (!owner) return false;
        if (owner == static_cast<core::BaseConnectableOwner*>(this)) return true;
        for (auto* ctx = owner->getContainerContext(); ctx; ctx = ctx->getParent())
            if (ctx == static_cast<core::ContainerContext*>(this)) return true;
        return false;
    };
    std::unordered_set<AssistSofaParamsWrapper*> needsInput, needsOutput;
    if (auto* scene = core::RootContext::getRootContext()) {
        for (auto connection : scene->getAllConnections()) {
            if (!connection || !connection->first || !connection->second) continue;
            auto* first = connection->first;
            auto* second = connection->second;
            const auto check = [&](core::BaseConnectable* candidate,
                                   core::BaseConnectable* peer) {
                auto* data = dynamic_cast<AssistSofaParamsWrapper*>(candidate);
                if (!data || !inside(data->getConnectableOwner()) ||
                    inside(peer->getConnectableOwner())) return;
                // The SOFA adapter can pull from an external source, or an
                // external LinkOut can write directly to this Data. Both need
                // an input proxy. Only external readers need an output proxy.
                if (data->getLinked() == peer) needsInput.insert(data);
                if (peer->isConnectedTo(data)) {
                    if (dynamic_cast<core::BaseDataLinkOut*>(peer) ||
                        dynamic_cast<core::BaseDataListOutput*>(peer))
                        needsInput.insert(data);
                    else
                        needsOutput.insert(data);
                }
            };
            check(first, second);
            check(second, first);
        }
    }

    // Snapshot before unexport: erasing a shared_ptr invalidates the iterable.
    std::vector<core::BaseConnectable*> staleInputs, staleOutputs;
    for (auto* proxy : inputProxies()) {
        auto* data = dynamic_cast<AssistSofaParamsWrapper*>(proxy->getConnectable());
        if (data && proxy->getOrigin() == core::BaseProxy::Origin::Runtime &&
            !needsInput.count(data))
            staleInputs.push_back(data);
    }
    for (auto* proxy : outputProxies()) {
        auto* data = dynamic_cast<AssistSofaParamsWrapper*>(proxy->getConnectable());
        if (data && proxy->getOrigin() == core::BaseProxy::Origin::Runtime &&
            !needsOutput.count(data))
            staleOutputs.push_back(data);
    }

    // The generic unExport* guard treats ANY external edge as a reason to
    // retain a proxy. That is correct for conventional block exports but not
    // for SOFA: a Data can have external *output* consumers while its last
    // external *input* source was removed (and conversely). We already
    // computed the needed directions independently from the live connections,
    // and selected only runtime-origin proxies. Remove those directly rather
    // than letting the direction-agnostic guard retain an orphaned proxy.
    for (auto* data : staleInputs)
        core::BaseNodeContext::local_unExportInput(this, data);
    for (auto* data : staleOutputs)
        core::BaseNodeContext::local_unExportOutput(this, data);

    // SOFA Data owned by the root itself has an ASSIST container outside
    // SofaRoot; the normal path validator cannot create that first boundary.
    // In both root-owned and child-owned cases, the public endpoint belongs
    // to this root, so use the local (runtime-origin) export API directly.
    for (auto* data : needsInput)
        if (!findExportedAsInput(data))
            core::BaseNodeContext::local_exportInput(this, data, "");
    for (auto* data : needsOutput)
        if (!findExportedAsOutput(data))
            core::BaseNodeContext::local_exportOutput(this, data, "");
}

int SofaRootClass = assist::core::ObjectFactory::RegisterObject()
.add<SofaRoot>();


}
