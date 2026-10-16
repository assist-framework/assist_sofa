#pragma once

#include <cstddef>
#include <unordered_set>
#include <utility>
#include <vector>

namespace assist::sofaplugin {

// Mapping-independent chain policy. The callback reports whether the state
// is mapped, and returns ALL upstream candidates if so. An unmapped state is
// the source. Multiple inputs, cycles, missing sources and unbounded paths
// intentionally refuse to choose a translation target.
template<class State, class Upstream>
State* uniqueMappingSource(State* selected, Upstream upstream, std::size_t maxDepth = 64)
{
    std::unordered_set<State*> visited;
    State* current = selected;
    for (std::size_t depth = 0; depth < maxDepth && current; ++depth) {
        if (!visited.insert(current).second)
            return nullptr;
        auto link = upstream(current); // pair<bool mapped, vector<State*> parents>
        if (!link.first)
            return current;
        if (link.second.size() != 1 || !link.second.front())
            return nullptr;
        current = link.second.front();
    }
    return nullptr;
}

} // namespace assist::sofaplugin
