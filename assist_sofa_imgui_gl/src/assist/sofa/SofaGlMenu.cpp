#include <assist/sofa/SofaGlMenu.h>
#include <assist/gl/GLMenu.h>

namespace assist::sofaplugin {

inline void updateFlags(SofaDisplayFlag * flag, const char * str) {
    ImGui::PushID(&flag);

    bool f = flag->getFlag(str);
    if (ImGui::Checkbox(str,&f)) {
        flag->setFlag(str,f);
    }
    ImGui::PopID();
}

void sofaMenuFlags(SofaDisplayFlag * flags) {
    updateFlags(flags,"showAll");
    updateFlags(flags,"showVisual");
    updateFlags(flags,"showVisualModels");
    updateFlags(flags,"showBehavior");
    updateFlags(flags,"showBehaviorModels");
    updateFlags(flags,"showForceFields");
    updateFlags(flags,"showInteractionForceFields");
    updateFlags(flags,"showCollision");
    updateFlags(flags,"showCollisionModels");
    updateFlags(flags,"showBoundingCollisionModels");
    updateFlags(flags,"showDetectionOutputs");
    updateFlags(flags,"showMapping");
    updateFlags(flags,"showMappings");
    updateFlags(flags,"showMechanicalMappings");
    updateFlags(flags,"showOptions");
    updateFlags(flags,"showAdvancedRendering");
    updateFlags(flags,"showWireFrame");
    updateFlags(flags,"showNormals");
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    assist::gl::GLMainMenuFactory::add<SofaDisplayFlag>(&sofaMenuFlags);
}


}
