#include <assist/sofa/SofaGlMenu.h>
#include <assist/gl/GLMenu.h>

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

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    assist::gl::GLMainMenuFactory::add<SofaDisplayFlag>(&sofaMenuFlags);
}


}
