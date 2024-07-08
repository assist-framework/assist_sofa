#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>

#include <assist/sofaplugin/SofaObject.h>
#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/component/visual/VisualModelImpl.h>


#include <sofa/gl/DrawToolGL.h>
#include <sofa/core/visual/VisualModel.h>


namespace std {

inline std::istream& operator>>(std::istream& in, std::map<std::string,bool> & map)
{
    std::string tempVal;

    while(std::getline(in, tempVal, ' '))
    {
        map[tempVal] = true;
    }
    return in;
}

inline std::ostream& operator<<(std::ostream& out, const std::map<std::string,bool>& map)
{
    for(auto item : map)
        if(item.second)
            out<<item.first<<" ";
    return out;
}

}

namespace assist::sofaplugin {

class SofaObjectDrawer : public gl::VisualModel<SofaObject > {
public:

    typedef std::shared_ptr<SofaObjectDrawer> SPtr;

    core::Params<std::map<std::string,bool> > d_visualParams;

    SofaObjectDrawer()
    : d_visualParams(initParams(&d_visualParams , "VisualFlags",  "Visual Params")) {
        std::map<std::string,bool> & flags = d_visualParams.beginEdit();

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

        d_visualParams.endEdit();
    }

    bool getFlag(const std::string & str) {
        const std::map<std::string,bool> & flags = d_visualParams.getValue();
        auto it = flags.find(str);
        if (it==flags.cend()) return false;
        return it->second;
    }


    void setFlag(const std::string & str, bool flag) {
        std::map<std::string,bool> & flags = d_visualParams.beginEdit();
        auto it = flags.find(str);
        if (it==flags.cend()) return;
         it->second = flag;
    }

    void computeBBox(assist::gl::BoundingBox & bbox) override {
        getThis()->getSofaObject()->computeBBox(sofa::core::ExecParams::defaultInstance());

        auto bbox_sofa = getThis()->getSofaObject()->f_bbox.getValue();
        if (bbox_sofa.isValid()) {
            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
        }
    }

    void init() override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();
        if (sofa::component::visual::VisualModelImpl * v = dynamic_cast<sofa::component::visual::VisualModelImpl*>(sofa)) {
            v->initVisual();
            v->updateBuffers();
        }
        else if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            //Needed for SurfaceXRayRenderer because it's a VisualModel and not a VisualModelImpl.
            //Should it be a VisualModelImpl instead?
            v->initVisual();
        }
    }

    void preDraw(BaseVisualModel::DisplayFlag * flag) override {
//        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

        m_vparams.drawTool() = getDrawTools();
        m_vparams.setSupported(sofa::core::visual::API_OpenGL);

//        glClearDepth(1.0);
//        if(!glIsEnabled(GL_LIGHTING))
//            glEnable(GL_LIGHTING);
//        if(!glIsEnabled(GL_DEPTH_TEST))
//            glEnable(GL_DEPTH_TEST) ;


//        glShadeModel(GL_SMOOTH);
//        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
//        glColor4f(1, 1, 1, 1);
//        glDisable(GL_COLOR_MATERIAL);

//                sofa::simulation::getSimulation()->updateVisual(root.get());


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

        gl::VisualModel<SofaObject >::preDraw(flag);

        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();
        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            v->updateVisual();

            v->fwdDraw(&m_vparams);
        }
    }

    void draw(BaseVisualModel::DisplayFlag * /*cam*/) override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();

        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            v->drawVisual(&m_vparams);
            v->drawShadow(&m_vparams);
        }else sofa->draw(&m_vparams);
    }

    void drawTransparent(BaseVisualModel::DisplayFlag * /*cam*/) override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();

        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            v->drawTransparent(&m_vparams);
        } else sofa->draw(&m_vparams);
    }

    void postDraw(BaseVisualModel::DisplayFlag * /*cam*/) override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();

        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            v->bwdDraw(&m_vparams);
        }
    }

    static sofa::gl::DrawToolGL * getDrawTools() {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }

private:

    sofa::core::visual::VisualParams m_vparams;
};

}
