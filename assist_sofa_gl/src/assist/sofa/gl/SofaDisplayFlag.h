#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/sofa/gl/SofaLightBounce.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/gl/DrawToolGL.h>

namespace assist::sofaplugin {

class SofaDisplayFlag : public gl::DisplayFlag {
public:

    Params<bool> d_showAll;
    Params<bool> d_showVisual;
    Params<bool> d_showVisualModels;

    Params<bool> d_showBehavior;
    Params<bool> d_showBehaviorModels;
    Params<bool> d_showForceFields;
    Params<bool> d_showInteractionForceFields;

    Params<bool> d_showCollision;
    Params<bool> d_showCollisionModels;
    Params<bool> d_showBoundingCollisionModels;
    Params<bool> d_showDetectionOutputs;

    Params<bool> d_showMapping;
    Params<bool> d_showMappings;
    Params<bool> d_showMechanicalMappings;
    Params<bool> d_showOptions;
    Params<bool> d_showAdvancedRendering;
    Params<bool> d_showWireFrame;
    Params<bool> d_showNormals;
    Params<std::string> d_translucentSurface;
    Params<float> d_surfaceOpacity;
    Params<std::string> d_lightBounceSurface;
    Params<float> d_lightBounceStrength;
    Params<float> d_lightBounceRadius;
    Params<float> d_lightBounceOffset;
    Params<float> d_lightBounceSampleRadius;

    SofaDisplayFlag()
        : d_showAll(_init(true,  "showAll", "show all models"))

        , d_showVisual(_init(true,  "showVisual", "show visual components"))
        , d_showVisualModels(_init(true,  "showVisualModels", "show visual models"))

        , d_showBehavior(_init(false, "showBehavior", "show behavior components"))
        , d_showBehaviorModels(_init(false, "showBehaviorModels", "show behavior models"))
        , d_showForceFields(_init(false, "showForceFields", "show force fields"))
        , d_showInteractionForceFields(_init(false, "showInteractionForceFields", "show interaction force fields"))

        , d_showCollision(_init(false, "showCollision", "show collision components"))
        , d_showCollisionModels(_init(false, "showCollisionModels", "show collision models"))
        , d_showBoundingCollisionModels(_init(false, "showBoundingCollisionModels", "show bounding collision models"))
        , d_showDetectionOutputs(_init(false, "showDetectionOutputs", "show collision detection outputs"))

        , d_showMapping(_init(false, "showMapping", "show mapping components"))
        , d_showMappings(_init(false, "showMappings", "show mappings"))
        , d_showMechanicalMappings(_init(false, "showMechanicalMappings", "show mechanical mappings"))
        , d_showOptions(_init(false, "showOptions", "show display options"))
        , d_showAdvancedRendering(_init(false, "showAdvancedRendering", "show advanced rendering options"))
        , d_showWireFrame(_init(false, "showWireFrame", "show wireframe"))
        , d_showNormals(_init(false, "showNormals", "show normals"))
        , d_translucentSurface(_init(std::string{}, "translucentSurface", "Absolute path of a two-sided surface to draw translucently in this view"))
        , d_surfaceOpacity(_init(1.0f, "surfaceOpacity", "Opacity per face of the translucent surface"))
        , d_lightBounceSurface(_init(std::string{}, "lightBounceSurface", "Absolute SOFA visual model path for the light 0 bounce (contract with its shader: SofaLightBounce)"))
        , d_lightBounceStrength(_init(0.18f, "lightBounceStrength", "Diffuse light bounce strength"))
        , d_lightBounceRadius(_init(45.0f, "lightBounceRadius", "Diffuse light bounce radius in scene units"))
        , d_lightBounceOffset(_init(2.0f, "lightBounceOffset", "Distance from the wall toward the light in scene units"))
        , d_lightBounceSampleRadius(_init(2.0f, "lightBounceSampleRadius", "Radius used to average the surface texture color in scene units"))
    {
    }


    const char * getName() override {
        return "Sofa";
    }

    sofa::core::visual::VisualParams * getVParams() {
        return &m_vparams;
    }

    void updateLightBounce(sofa::simulation::Node& root, const gl::LightFlags& lights) {
        m_lightBounce.update(root, lights, {d_lightBounceSurface.getValue(), d_lightBounceStrength.getValue(),
            d_lightBounceRadius.getValue(), d_lightBounceOffset.getValue(), d_lightBounceSampleRadius.getValue()});
    }

    void applyLightBounceUniforms(bool visiblePass) const {
        m_lightBounce.applyUniforms(visiblePass, d_lightBounceRadius.getValue());
    }

    void update_sofa_params() {
        m_vparams.drawTool() = getDrawTools();
        m_vparams.setSupported(sofa::core::visual::API_OpenGL);

        auto& df = m_vparams.displayFlags();

        df.setShowAll(d_showAll.getValue());

        df.setShowVisual(d_showVisual.getValue());
        df.setShowVisualModels(d_showVisualModels.getValue());

        df.setShowBehavior(d_showBehavior.getValue());
        df.setShowBehaviorModels(d_showBehaviorModels.getValue());
        df.setShowForceFields(d_showForceFields.getValue());
        df.setShowInteractionForceFields(d_showInteractionForceFields.getValue());

        df.setShowCollision(d_showCollision.getValue());
        df.setShowCollisionModels(d_showCollisionModels.getValue());
        df.setShowBoundingCollisionModels(d_showBoundingCollisionModels.getValue());
        df.setShowDetectionOutputs(d_showDetectionOutputs.getValue());

        df.setShowMapping(d_showMapping.getValue());
        df.setShowMappings(d_showMappings.getValue());
        df.setShowMechanicalMappings(d_showMechanicalMappings.getValue());
        df.setShowOptions(d_showOptions.getValue());

        df.setShowAdvancedRendering(d_showAdvancedRendering.getValue());
        df.setShowWireFrame(d_showWireFrame.getValue());
        df.setShowNormals(d_showNormals.getValue());

        m_vparams.update();
    }

private:
    sofa::core::visual::VisualParams m_vparams;
    SofaLightBounce m_lightBounce;

    static sofa::gl::DrawToolGL * getDrawTools() {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }


};


}
