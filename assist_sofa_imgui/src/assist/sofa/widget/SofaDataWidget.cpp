#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/navigation/NavigationTree.h>
#include <assist/visual/inspector/DataInspector.h>
#include <assist/core/model/BaseData.h>
#include <unordered_set>

#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofa/widget/SofaEventWidget.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/Utils.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

namespace {

class SofaHierarchyChildren final : public visual::ImGuiHierarchyChildrenProvider {
public:
    bool childrenFor(core::InternalDataOwner* owner,
                     std::vector<core::InternalDataOwner*>& result) const override {
        auto* wrapper = dynamic_cast<AssistSofaNodeWrapper*>(owner);
        if (!wrapper) return false;
        auto* node = wrapper->getSofaObject();
        if (!node) return true;
        // SOFA's native ownership is the hierarchy source. Node Editor
        // detach/projection state must not hide children from the GL explorer.
        for (const auto& child : node->child)
            if (child)
                if (auto* wrapped = sofaplugin::toAssistNode(child.get()))
                    result.push_back(wrapped);
        for (const auto& object : node->object)
            if (object && object->getClassName() != "RequiredPlugin")
                if (auto* wrapped = sofaplugin::toAssistObject(object.get()))
                    result.push_back(wrapped);
        return true;
    }
};
const SofaHierarchyChildren sofaHierarchyChildren;

// Register the external-owner Data inspector in assist_sofa_imgui (shared by
// GL and Node Editor), rather than requiring assist_sofa_imgui_gl to be loaded.
template<class Owner>
void drawSofaDataFields(Owner* owner) {
    std::unordered_set<core::BaseData*> seen;
    bool any = false;
    for (auto* link : owner->getConnectable()) {
        auto* data = dynamic_cast<core::BaseData*>(link);
        if (data && seen.insert(data).second) {
            visual::draw_inspector_data(data);
            any = true;
        }
    }
    if (!any) ImGui::TextDisabled("No SOFA Data on this object.");
}

void drawSofaInspectorData(void* object) {
    auto* owner = static_cast<core::InternalDataOwner*>(object);
    if (auto* sofaNode = dynamic_cast<AssistSofaNodeWrapper*>(owner))
        drawSofaDataFields(sofaNode);
    else if (auto* sofaObject = dynamic_cast<AssistSofaObjectWrapper*>(owner))
        drawSofaDataFields(sofaObject);
}

bool sofaInspectorOwner(core::InternalDataOwner* owner, visual::InspectorContext& context) {
    if (!dynamic_cast<AssistSofaNodeWrapper*>(owner) &&
        !dynamic_cast<AssistSofaObjectWrapper*>(owner))
        return false;
    context.data_object = owner;
    context.draw_external_data = &drawSofaInspectorData;
    return true;
}

} // namespace

static void initialize_widget(void) __attribute__((constructor));
static void initialize_widget(void) {
    visual::register_inspector_owner_data(&sofaInspectorOwner);
    visual::register_hierarchy_children_provider(&sofaHierarchyChildren);
    visual::WidgetFactory::RegisterWidget()
        .add<SofaVisualParamsWidget >()
        //.add<SofaSimulationWidget >()
        .add<visual::VectorDataWidgetTemplate<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord>, double, 3>>()
        .add<visual::VectorDataWidgetTemplate<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord>, double, 7>>()
        //.add_widget<SofaEventWidget>()
    ;
}


}
