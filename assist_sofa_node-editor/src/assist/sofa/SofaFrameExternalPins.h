#pragma once

// Transient SOFA external-pin collection shared only by nested buildFrame()
// calls during a *single* synchronous EditorFrameGraph reconstruction. Keeping
// the cache on the stack of the outermost SOFA frame makes graph mutations,
// detachment, and visibility changes visible again on the very next frame.
#include <assist/visual/NodeEditor.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace assist::visual::sofa_frame_external {

using ConnectableSet = std::unordered_set<core::BaseConnectable*>;

struct Cache {
    std::unordered_map<sofaplugin::AssistSofaNodeWrapper*, ConnectableSet> descendants;

    const ConnectableSet& collect(sofaplugin::AssistSofaNodeWrapper* node) {
        auto [it, inserted] = descendants.try_emplace(node);
        if (!inserted) return it->second;
        // Hash-map recursion may rehash: keep a pointer to its stable value,
        // not an iterator (which would be invalidated by further insertions).
        ConnectableSet* result = &it->second;

        // Resolve the object's pin GUI at most once for this subtree in this
        // frame. The outer frames receive the same set union as the original
        // recursive find_external() traversal (including the detached filter).
        const auto* sofaNode = node ? node->getSofaObject() : nullptr;
        if (!sofaNode) return *result;
        for (const auto& object : sofaNode->object) {
            if (!object) continue;
            auto* assist = sofaplugin::toAssistObject(object.get());
            if (!assist) continue;
            for (auto* pin : assist->getConnectable())
                if (NodeEditor::toPinGui(pin)) result->insert(pin);
        }
        for (const auto& child : sofaNode->child) {
            if (!child) continue;
            auto* wrappedChild = sofaplugin::toAssistNode(child.get());
            if (!wrappedChild || wrappedChild->isDetached()) continue;
            const auto& childPins = collect(wrappedChild);
            result->insert(childPins.begin(), childPins.end());
        }
        return *result;
    }
};

inline thread_local Cache* current = nullptr;

class BuildScope {
public:
    BuildScope() {
        if (!current) {
            m_owned = std::make_unique<Cache>();
            current = m_owned.get();
        }
    }
    ~BuildScope() {
        if (m_owned) current = nullptr;
    }
    BuildScope(const BuildScope&) = delete;
    BuildScope& operator=(const BuildScope&) = delete;
private:
    std::unique_ptr<Cache> m_owned;
};

// Read-only view into the current synchronous BuildScope. Never retain it
// beyond buildFrame: the scoped cache is rebuilt on every redraw.
inline const ConnectableSet& external_view(
    sofaplugin::AssistSofaNodeWrapper* node) {
    static const ConnectableSet empty;
    if (!node || !current) return empty;
    return current->collect(node);
}

inline void find_external(sofaplugin::AssistSofaNodeWrapper* node,
                          ConnectableSet& external) {
    if (!node) return;
    if (current) {
        const auto& pins = current->collect(node);
        external.insert(pins.begin(), pins.end());
    } else {
        Cache local;
        const auto& pins = local.collect(node);
        external.insert(pins.begin(), pins.end());
    }
}

} // namespace assist::visual::sofa_frame_external
