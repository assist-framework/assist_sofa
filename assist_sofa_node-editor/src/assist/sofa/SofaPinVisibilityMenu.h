#pragma once

#include <assist/sofa/SofaWrapperGui.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/Utils.h>

#include <algorithm>
#include <map>
#include <string>
#include <unordered_set>
#include <vector>

namespace assist::visual {

// Key a menu row by its actual pin, never by its display name: SOFA data and
// ASSIST parameters (and even two SOFA data) may legitimately share a name.
// This menu is evaluated only when "Pins" is expanded, avoiding an extra
// pass through large SOFA scenes during ordinary node-editor rendering.
template<class SofaOwner>
void drawSofaPinVisibilityMenu(SofaOwner* owner, const std::string& filter) {
    if (!ImGui::TreeNode("Pins")) return;

    struct Entry {
        std::string name;
        NodePinGui* gui;
        bool sofa;
    };
    std::vector<Entry> entries;
    std::unordered_set<NodePinGui*> seen;
    std::map<std::string, unsigned> nameCounts;
    for (auto* connectable : owner->getConnectable()) {
        if (!connectable) continue;
        std::string name = connectable->getName();
        if (!filter.empty() && to_lower(name).find(filter) == std::string::npos)
            continue;
        NodePinGui* gui = NodeEditor::toPinGui(connectable);
        if (!gui || !seen.insert(gui).second) continue;
        const bool sofa = dynamic_cast<sofaplugin::AssistSofaParamsWrapper*>(connectable) != nullptr;
        entries.push_back({std::move(name), gui, sofa});
        ++nameCounts[entries.back().name];
    }
    std::stable_sort(entries.begin(), entries.end(),
                     [](const Entry& a, const Entry& b) { return a.name < b.name; });

    std::map<std::string, unsigned> duplicateLabels;
    for (const Entry& entry : entries) {
        ImGui::PushID(entry.gui);
        std::string label = entry.name;
        if (nameCounts[entry.name] > 1) {
            label += entry.sofa ? " [SOFA]" : " [ASSIST]";
            const unsigned index = ++duplicateLabels[label];
            if (index > 1) label += " #" + std::to_string(index);
        }
        bool visible = entry.gui->isExplicitlyVisible();
        if (ImGui::Checkbox(label.c_str(), &visible))
            entry.gui->setVisible(visible);
        ImGui::PopID();
    }
    ImGui::TreePop();
}

} // namespace assist::visual
