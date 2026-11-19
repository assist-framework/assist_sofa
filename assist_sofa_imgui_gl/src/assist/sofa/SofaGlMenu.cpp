#include <assist/sofa/SofaGlMenu.h>
#include <assist/gl/GLMenu.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/inspector/DataInspector.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/SofaFactory.h>

#include <unordered_set>

namespace assist::sofaplugin {

inline void updateParamCheckbox(Params<bool>& param) {
    ImGui::PushID(&param);

    bool value = param.getValue();
    if (ImGui::Checkbox(param.getName(), &value))
    {
        param.setValue(value);
    }

    ImGui::PopID();
}

void sofaMenuFlags(SofaDisplayFlag* flags)
{
    if (!flags->d_lightBounceSurface.getValue().empty()) {
        auto& strength = flags->d_lightBounceStrength;
        float intensity = strength.getValue();
        ImGui::PushID(&strength);
        if (ImGui::SliderFloat("Light bounce intensity", &intensity, 0.0f, 1.0f, "%.2f"))
            strength.setValue(intensity);
        ImGui::PopID();
        ImGui::Separator();
    }

    updateParamCheckbox(flags->d_showAll);

    updateParamCheckbox(flags->d_showVisual);
    updateParamCheckbox(flags->d_showVisualModels);

    updateParamCheckbox(flags->d_showBehavior);
    updateParamCheckbox(flags->d_showBehaviorModels);
    updateParamCheckbox(flags->d_showForceFields);
    updateParamCheckbox(flags->d_showInteractionForceFields);

    updateParamCheckbox(flags->d_showCollision);
    updateParamCheckbox(flags->d_showCollisionModels);
    updateParamCheckbox(flags->d_showBoundingCollisionModels);
    updateParamCheckbox(flags->d_showDetectionOutputs);

    updateParamCheckbox(flags->d_showMapping);
    updateParamCheckbox(flags->d_showMappings);
    updateParamCheckbox(flags->d_showMechanicalMappings);
    updateParamCheckbox(flags->d_showOptions);

    updateParamCheckbox(flags->d_showAdvancedRendering);
    updateParamCheckbox(flags->d_showWireFrame);
    updateParamCheckbox(flags->d_showNormals);
}

// SOFA contributes an inspector for its external object wrappers.
 // Hierarchy comes from the actual OpenGL visual getChilds(), never from a
 // SOFA-specific callback or the Node Editor's detached presentation state.
static void drawSofaObjectData(void* object) {
    auto* wrapper = static_cast<AssistSofaObjectWrapper*>(object);
    if (!wrapper) return;
    std::unordered_set<core::BaseData*> seen;
    bool any = false;
    for (auto* link : wrapper->getConnectable()) {
        if (auto* data = dynamic_cast<core::BaseData*>(link)) {
            if (seen.insert(data).second) {
                visual::draw_inspector_data(data);
                any = true;
            }
        }
    }
    if (!any) ImGui::TextDisabled("No SOFA Data on this object.");
}

static bool sofaInspectorData(core::InternalDataOwner* owner,
                              visual::InspectorContext& context) {
    auto* wrapper = dynamic_cast<AssistSofaObjectWrapper*>(owner);
    if (!wrapper) return false;
    context.data_object = wrapper;
    context.draw_external_data = &drawSofaObjectData;
    return true;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    assist::gl::GLMainMenuFactory::add<SofaDisplayFlag>(&sofaMenuFlags);
    visual::register_inspector_owner_data(&sofaInspectorData);
}


}
