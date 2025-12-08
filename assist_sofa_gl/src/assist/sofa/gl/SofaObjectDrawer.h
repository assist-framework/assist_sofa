#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/component/visual/VisualModelImpl.h>


#include <sofa/gl/DrawToolGL.h>
#include <sofa/core/visual/VisualModel.h>


namespace assist::sofaplugin {

class SofaObjectDrawer : public gl::VisualModel<sofaplugin::BaseAssistSofaWrapper> {
public:

    typedef std::shared_ptr<SofaObjectDrawer> SPtr;

//    core::Params<SofaDisplayFlag> d_visualParams;

    SofaObjectDrawer(sofaplugin::BaseAssistSofaWrapper * o, gl::BaseVisualModel * parent)
    : gl::VisualModel<sofaplugin::BaseAssistSofaWrapper>(o,parent)
//    : d_visualParams(initParams(&d_visualParams , "VisualFlags",  "Visual Params"))
    {
//        std::map<std::string,bool> & flags = d_visualParams.beginEdit();

//        flags["showAll"] = true;
//        flags["showVisual"] = true;
//        flags["showVisualModels"] = true;

//        flags["showBehavior"] = false;
//        flags["showBehaviorModels"] = false;
//        flags["showForceFields"] = false;
//        flags["showInteractionForceFields"] = false;

//        flags["showCollision"] = false;
//        flags["showCollisionModels"] = false;
//        flags["showBoundingCollisionModels"] = false;
//        flags["showDetectionOutputs"] = false;

//        flags["showMapping"]   = false;
//        flags["showMappings"]   = false;
//        flags["showMechanicalMappings"] = false;
//        flags["showOptions"]   = false;
//        flags["showAdvancedRendering"] = false;
//        flags["showWireFrame"] = false;
//        flags["showNormals"]   = false;

//        d_visualParams.endEdit();
    }

//    inline bool getFlag(SofaDisplayFlag::SPtr sofa, const std::string & str) {
////        const SofaDisplayFlag & flags = d_visualParams.getValue();
////        if (flags.hasFlag(str)) return flags.getFlag(str);
////        else
//            return sofa->getFlag(str);
//    }

    void computeBBox(assist::gl::BoundingBox & bbox) override {
        getThis()->getSofa()->computeBBox(sofa::core::ExecParams::defaultInstance());

        const auto & bbox_sofa = getThis()->getSofa()->f_bbox.getValue();
        if (bbox_sofa.isValid()) {
            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
        }
    }

    std::string getFullName() const override {
        return m_object->getSofa()->getClassName() + ":" + m_object->getSofa()->getName();
    }

//     void init() override {
//         sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofa();
//         if (sofa::component::visual::VisualModelImpl * v = dynamic_cast<sofa::component::visual::VisualModelImpl*>(sofa)) {
//             v->initVisual();
//             v->updateBuffers();
//         }
//         else if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
//             //Needed for SurfaceXRayRenderer because it's a VisualModel and not a VisualModelImpl.
//             //Should it be a VisualModelImpl instead?
//             v->initVisual();
//         }
//     }

    void preDraw(const gl::DisplayFlag * flag) override {
//        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

//        SofaDisplayFlag::SPtr sofa_flag = flag->get_or_create<SofaDisplayFlag>();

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


        m_vparams.displayFlags().setShowAll(flag->getFlag("showAll"));
        m_vparams.displayFlags().setShowVisual(flag->getFlag("showVisual"));
        m_vparams.displayFlags().setShowVisualModels(flag->getFlag("showVisualModels"));

        m_vparams.displayFlags().setShowBehavior(flag->getFlag("showBehavior"));
        m_vparams.displayFlags().setShowBehaviorModels(flag->getFlag("showBehaviorModels"));
        m_vparams.displayFlags().setShowForceFields(flag->getFlag("showForceFields"));
        m_vparams.displayFlags().setShowInteractionForceFields(flag->getFlag("showInteractionForceFields"));

        m_vparams.displayFlags().setShowCollision(flag->getFlag("showCollision"));
        m_vparams.displayFlags().setShowCollisionModels(flag->getFlag("showCollisionModels"));
        m_vparams.displayFlags().setShowBoundingCollisionModels(flag->getFlag("showBoundingCollisionModels"));
        m_vparams.displayFlags().setShowDetectionOutputs(flag->getFlag("showDetectionOutputs"));

        m_vparams.displayFlags().setShowMapping(flag->getFlag("showMapping"));
        m_vparams.displayFlags().setShowMappings(flag->getFlag("showMappings"));
        m_vparams.displayFlags().setShowMechanicalMappings(flag->getFlag("showMechanicalMappings"));
        m_vparams.displayFlags().setShowOptions(flag->getFlag("showOptions"));

        m_vparams.displayFlags().setShowAdvancedRendering(flag->getFlag("showAdvancedRendering"));
        m_vparams.displayFlags().setShowWireFrame(flag->getFlag("showWireFrame"));
        m_vparams.displayFlags().setShowNormals(flag->getFlag("showNormals"));

        m_vparams.update();

//        gl::VisualModel<SofaObject >::preDraw(flag);

         sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofa();
         if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
             v->updateVisual(&m_vparams);

            v->fwdDraw(&m_vparams);
        }
    }

    void draw(const gl::DisplayFlag * /*cam*/) override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofa();

        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            v->drawVisual(&m_vparams);
//            v->drawShadow(&m_vparams);
        }else sofa->draw(&m_vparams);
    }

    void drawTransparent(const gl::DisplayFlag * /*cam*/) override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofa();

        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
            v->drawTransparent(&m_vparams);
        } else sofa->draw(&m_vparams);
    }

    void postDraw(const gl::DisplayFlag * /*cam*/) override {
        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofa();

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
