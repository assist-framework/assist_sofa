#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/gl/DrawToolGL.h>

namespace assist::sofaplugin {

class SofaDisplayFlag : public gl::DisplayFlag {
public:

    SofaDisplayFlag() {
       flags["showAll"] = true;
       flags["showVisual"] = true;
       flags["showVisualModels"] = true;

       flags["showBehavior"] = false;
       flags["showBehaviorModels"] = false;
       flags["showForceFields"] = false;
       flags["showInteractionForceFields"] = false;

       flags["showCollision"] = false;
       flags["showCollisionModels"] = false;
       flags["showBoundingCollisionModels"] = false;
       flags["showDetectionOutputs"] = false;

       flags["showMapping"]   = false;
       flags["showMappings"]   = false;
       flags["showMechanicalMappings"] = false;
       flags["showOptions"]   = false;
       flags["showAdvancedRendering"] = false;
       flags["showWireFrame"] = false;
       flags["showNormals"]   = false;
    }

    const char * getName() override {
        return "Sofa";
    }

    sofa::core::visual::VisualParams * getVParams() {
        return &m_vparams;
    }

    void update_sofa_params() {
        m_vparams.drawTool() = getDrawTools();
        m_vparams.setSupported(sofa::core::visual::API_OpenGL);

        m_vparams.displayFlags().setShowAll(getFlag("showAll"));
        m_vparams.displayFlags().setShowVisual(getFlag("showVisual"));
        m_vparams.displayFlags().setShowVisualModels(getFlag("showVisualModels"));

        m_vparams.displayFlags().setShowBehavior(getFlag("showBehavior"));
        m_vparams.displayFlags().setShowBehaviorModels(getFlag("showBehaviorModels"));
        m_vparams.displayFlags().setShowForceFields(getFlag("showForceFields"));
        m_vparams.displayFlags().setShowInteractionForceFields(getFlag("showInteractionForceFields"));

        m_vparams.displayFlags().setShowCollision(getFlag("showCollision"));
        m_vparams.displayFlags().setShowCollisionModels(getFlag("showCollisionModels"));
        m_vparams.displayFlags().setShowBoundingCollisionModels(getFlag("showBoundingCollisionModels"));
        m_vparams.displayFlags().setShowDetectionOutputs(getFlag("showDetectionOutputs"));

        m_vparams.displayFlags().setShowMapping(getFlag("showMapping"));
        m_vparams.displayFlags().setShowMappings(getFlag("showMappings"));
        m_vparams.displayFlags().setShowMechanicalMappings(getFlag("showMechanicalMappings"));
        m_vparams.displayFlags().setShowOptions(getFlag("showOptions"));

        m_vparams.displayFlags().setShowAdvancedRendering(getFlag("showAdvancedRendering"));
        m_vparams.displayFlags().setShowWireFrame(getFlag("showWireFrame"));
        m_vparams.displayFlags().setShowNormals(getFlag("showNormals"));

        m_vparams.update();

    }

    bool getFlag(const char * flag) {
        return flags[flag];
    }

    void setFlag(const char * str,bool b) {
        flags[str] = b;
    }


private:
    sofa::core::visual::VisualParams m_vparams;
    std::map<std::string,bool> flags;

    static sofa::gl::DrawToolGL * getDrawTools() {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }


};


}
