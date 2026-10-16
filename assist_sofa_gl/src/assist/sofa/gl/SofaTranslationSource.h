#pragma once

#include <assist/sofa/gl/UniqueMappingSource.h>

#include <sofa/core/BaseMapping.h>
#include <sofa/core/BaseState.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/core/objectmodel/BaseLink.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/Node.h>

#include <algorithm>
#include <unordered_set>
#include <utility>
#include <vector>

namespace assist::sofaplugin {

// Look up mappings by their declared *output state*, not by scene tree
// ancestry. SOFA visual mappings can be non-mechanical, so testing only
// Node::mechanicalMapping would miss common OglModel/VisualModelImpl cases.
inline std::pair<bool, std::vector<sofa::core::BaseState*>>
directMappingInputs(sofa::core::BaseState* output)
{
    using State = sofa::core::BaseState;
    using Mapping = sofa::core::BaseMapping;

    auto* node = output
        ? dynamic_cast<sofa::simulation::Node*>(output->getContext())
        : nullptr;
    if (!node)
        return {true, {}}; // no known context => unsafe to edit

    bool mapped = false;
    std::vector<State*> inputs;
    std::unordered_set<Mapping*> examined;

    auto inspect = [&](Mapping* mapping) {
        if (!mapping || !examined.insert(mapping).second) return;
        const auto targets = mapping->getTo();
        if (std::find(targets.begin(), targets.end(), output) == targets.end())
            return;

        mapped = true;
        const auto sources = mapping->getFrom();
        // Collect all sources and all matching mapping links. A multi-source
        // mapping must not silently select one mechanical parent.
        inputs.insert(inputs.end(), sources.begin(), sources.end());
    };

    for (auto* mapping : node->mapping)
        inspect(mapping);
    inspect(node->mechanicalMapping.get());

    return {mapped, std::move(inputs)};
}

// From the selected visual to exactly one independent MechanicalState.
// VisualModelImpl is itself BaseState, so its mapping output can be followed
// directly. CudaVisualModel<DataTypes> is NOT a BaseState: it derives from
// VisualModel and exposes a strongly typed SingleLink named "state" to
// core::State<DataTypes>. Resolve that registered SOFA link generically so
// assist_sofa_gl does not depend on, include or link the CUDA plugin.
// Never fall back to an unrelated node state when an explicit state link
// exists but is unresolved. Do not write any mapped output coordinates.
inline sofa::core::BaseState* renderedStateForObject(sofa::core::objectmodel::BaseObject* object)
{
    if (!object) return nullptr;

    if (auto* state = dynamic_cast<sofa::core::BaseState*>(object))
        return state;

    if (!dynamic_cast<sofa::core::visual::VisualModel*>(object))
        return nullptr;

    // CUDA's CudaVisualModel is a VisualModel, not a State. Its registered
    // "state" SingleLink points to its *actual* rendering positions.
    // An unresolved link must not redirect edits to an unrelated sibling.
    if (auto* link = object->findLink("state"))
        return dynamic_cast<sofa::core::BaseState*>(link->getLinkedBase());

    auto* node = dynamic_cast<sofa::simulation::Node*>(object->getContext());
    return node ? node->mechanicalState.get() : nullptr;
}

inline sofa::core::behavior::BaseMechanicalState*
translationSourceForObject(sofa::core::objectmodel::BaseObject* object)
{
    auto* selected = renderedStateForObject(object);
    if (!selected) return nullptr;

    auto* source = uniqueMappingSource(selected, [](auto* output) {
        return directMappingInputs(output);
    });

    auto* mechanical = dynamic_cast<sofa::core::behavior::BaseMechanicalState*>(source);
    return mechanical && mechanical->getSize() > 0 ? mechanical : nullptr;
}

// After an upstream edit in a PAUSED simulation, update precisely the
// mapping chain ending at the selected rendered state. A normal timestep
// propagates the mappings, but an interactive drag must be visible before
// the solver runs again. Walk in source-to-output order; reject ambiguity.
inline bool updateRenderedMappingChain(sofa::core::objectmodel::BaseObject* object)
{
    auto* selected = renderedStateForObject(object);
    if (!selected) return false;

    std::unordered_set<sofa::core::BaseState*> visited;
    std::vector<sofa::core::BaseMapping*> reverseChain;
    auto* current = selected;

    for (std::size_t depth = 0; depth < 64 && current; ++depth) {
        if (!visited.insert(current).second) return false;
        auto* node = dynamic_cast<sofa::simulation::Node*>(current->getContext());
        if (!node) return false;

        sofa::core::BaseMapping* matched = nullptr;
        bool ambiguous = false;
        std::unordered_set<sofa::core::BaseMapping*> examined;
        auto inspect = [&](sofa::core::BaseMapping* mapping) {
            if (!mapping || !examined.insert(mapping).second) return;
            const auto outputs = mapping->getTo();
            if (std::find(outputs.begin(), outputs.end(), current) == outputs.end())
                return;
            if (matched) { ambiguous = true; return; }
            matched = mapping;
        };
        for (auto* mapping : node->mapping) inspect(mapping);
        inspect(node->mechanicalMapping.get());
        if (ambiguous) return false;
        if (!matched) {
            // Only update when there is a unique independent source.
            if (!dynamic_cast<sofa::core::behavior::BaseMechanicalState*>(current))
                return reverseChain.empty();
            for (auto it = reverseChain.rbegin(); it != reverseChain.rend(); ++it)
                (*it)->apply();
            return true;
        }
        const auto sources = matched->getFrom();
        if (sources.size() != 1 || !sources.front()) return false;
        reverseChain.push_back(matched);
        current = sources.front();
    }
    return false;
}

} // namespace assist::sofaplugin
