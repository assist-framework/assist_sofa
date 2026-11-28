#include <assist/sofa/SofaGlMenu.h>
#include <assist/gl/GLMenu.h>
#include <assist/visual/inspector/InspectorTabs.h>
#include <assist/visual/inspector/DataInspector.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/SofaFactory.h>

#include <unordered_set>

namespace assist::sofaplugin {

void addSofaCategory(assist::gl::RenderingCategoryRegistry::Controls& controls,
                     const char* path, bool defaultValue, Params<bool>& value)
{
    controls.push_back({
        path,
        defaultValue,
        [&value]() { return value.getValue(); },
        [&value](bool enabled) { value.setValue(enabled); }
    });
}

void collectSofaCategories(
    SofaDisplayFlag* flags,
    assist::gl::RenderingCategoryRegistry::Controls& controls)
{
    addSofaCategory(controls, "SOFA", true, flags->d_showAll);
    addSofaCategory(controls, "SOFA/Visual", true, flags->d_showVisual);
    addSofaCategory(controls, "SOFA/Visual/Models", true, flags->d_showVisualModels);
    addSofaCategory(controls, "SOFA/Behavior", false, flags->d_showBehavior);
    addSofaCategory(controls, "SOFA/Behavior/Models", false, flags->d_showBehaviorModels);
    addSofaCategory(controls, "SOFA/Behavior/Force fields", false, flags->d_showForceFields);
    addSofaCategory(controls, "SOFA/Behavior/Interaction force fields", false,
                    flags->d_showInteractionForceFields);
    addSofaCategory(controls, "SOFA/Collision", false, flags->d_showCollision);
    addSofaCategory(controls, "SOFA/Collision/Models", false, flags->d_showCollisionModels);
    addSofaCategory(controls, "SOFA/Collision/Bounding models", false,
                    flags->d_showBoundingCollisionModels);
    addSofaCategory(controls, "SOFA/Collision/Detection outputs", false,
                    flags->d_showDetectionOutputs);
    addSofaCategory(controls, "SOFA/Mapping", false, flags->d_showMapping);
    addSofaCategory(controls, "SOFA/Mapping/Mappings", false, flags->d_showMappings);
    addSofaCategory(controls, "SOFA/Mapping/Mechanical mappings", false,
                    flags->d_showMechanicalMappings);
    addSofaCategory(controls, "SOFA/Rendering", false, flags->d_showOptions);
    addSofaCategory(controls, "SOFA/Rendering/Advanced", false,
                    flags->d_showAdvancedRendering);
    addSofaCategory(controls, "SOFA/Rendering/Wireframe", false, flags->d_showWireFrame);
    addSofaCategory(controls, "SOFA/Rendering/Normals", false, flags->d_showNormals);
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

static const bool initPluginAtLoad = []() {
    assist::gl::RenderingCategoryRegistry::add<SofaDisplayFlag>(
        &collectSofaCategories);
    visual::register_inspector_owner_data(&sofaInspectorData);
    return true;
}();


}
