#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/RequiredPlugin.h>
#include <sofa/gl/DrawToolGL.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/simulation/UpdateMappingEndEvent.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/simulation/VectorOperations.h>
#include <sofa/core/behavior/MultiVec.h>
#include <assist/gl/visual/VisualFactory.h>

namespace assist::sofaplugin {

class SofaRootDrawer : public gl::VisualModel<SofaRoot> {
public:

    typedef std::shared_ptr<SofaRootDrawer> SPtr;

//    core::Params<SofaDisplayFlag> d_visualParams;

    SofaRootDrawer(SofaRoot * p,BaseVisualModel * parent)
    : gl::VisualModel<SofaRoot>(p,parent)
//    , d_visualParams(initParams(&d_visualParams , "VisualFlags",  "Visual Params"))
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

//     inline bool getFlag(SofaDisplayFlag::SPtr sofa, const std::string & str) {
// //        const SofaDisplayFlag & flags = d_visualParams.getValue();
// //        if (flags.hasFlag(str)) return flags.getFlag(str);
// //        else
//         return sofa->getFlag(str);
//     }

    void update_child_models() override {
        for(auto it = m_object->getSofaObject()->child.begin(); it!=m_object->getSofaObject()->child.end(); ++it) {
            auto assist = dynamic_cast<AssistNode*>((*it).get());
            if (! assist) continue;
            auto w = assist->internalData().get<BaseVisualModel>();
            if (w==NULL) {
                auto widget = gl::VisualFactory::invoke(assist,this);
                if (widget != NULL) {
                    assist->internalData().set<BaseVisualModel>(std::shared_ptr<BaseVisualModel>(widget));
                }
            }
        }

        for(auto it = m_object->getSofaObject()->object.begin(); it!=m_object->getSofaObject()->object.end(); ++it) {
            auto assist = sofaplugin::toAssist(*it);
            auto w = assist->internalData().get<BaseVisualModel>();
            if (w==NULL) {
                auto widget = gl::VisualFactory::invoke(assist,this);
                if (widget != NULL) {
                    assist->internalData().set<BaseVisualModel>(std::shared_ptr<BaseVisualModel>(widget));
                }
            }
        }
    }

    // class VisualComputeBBoxVisitor : public sofa::simulation::BaseMechanicalVisitor {
    // public:
    //     VisualComputeBBoxVisitor(assist::gl::BoundingBox & bbox)
    //     : sofa::simulation::BaseMechanicalVisitor(sofa::core::ExecParams::defaultInstance())
    //     , m_bbox(bbox)
    //     {}

    //     Result fwdMechanicalState(sofa::simulation::Node* /*node*/, sofa::core::behavior::BaseMechanicalState* mm) override {
    //         for (unsigned i=0;i<mm->getSize();i++) {
    //             Vec3d pos(mm->getPX(i),mm->getPY(i),mm->getPZ(i));
    //             m_bbox.include(pos);
    //         }

    //         return RESULT_CONTINUE;
    //     }
    // private:
    //     assist::gl::BoundingBox & m_bbox;
    // };

//     void computeBBox(assist::gl::BoundingBox & bbox) override {
//         VisualComputeBBoxVisitor vv(bbox);
//         auto * sofa = getThis()->getSofaObject();
//         vv.execute ( sofa );

// //        bbox.include(vv.minBBox);
// //        bbox.include(vv.maxBBox);
// //        std::cout << "COMPUTE BBOX" << std::endl;

// //        const auto & bbox_sofa = getThis()->getSofaObject()->f_bbox.getValue();
// //        if (bbox_sofa.isValid()) {
// //            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
// //            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
// //        }
// //        std::cout << Vector3(vv.minBBox) << " " << Vector3(vv.maxBBox) << std::endl;
//     }

    void init() override {

        sofa::simulation::VisualInitVisitor vv(sofa::core::visual::VisualParams::defaultInstance());
        auto * sofa = getThis()->getSofaObject();
        vv.execute ( sofa );

        sofa::simulation::VisualUpdateVisitor vup2( &m_vparams);
        vup2.execute ( sofa );

//        sofa::simulation::getSimulation()->initTextures(sofa);

//        auto * sofa = getThis()->getSofaObject();
//        if (sofa::component::visual::VisualModelImpl * v = dynamic_cast<sofa::component::visual::VisualModelImpl*>(sofa)) {
//            v->initVisual(sofa::core::visual::VisualParams::defaultInstance());
//            v->updateBuffers();
//        }
//        else if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
//            //Needed for SurfaceXRayRenderer because it's a VisualModel and not a VisualModelImpl.
//            //Should it be a VisualModelImpl instead?
//            v->initVisual(sofa::core::visual::VisualParams::defaultInstance());
//        }
    }

    void preDraw(const gl::DisplayFlag * flag) override {
//        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

        // SofaDisplayFlag::SPtr sofa_flag = flag->get_or_create<SofaDisplayFlag>();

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

//        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();
//        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
//            v->updateVisual(sofa::core::visual::VisualParams::defaultInstance());

//            v->fwdDraw(&m_vparams);
//        }

//        {

//		}
        //        sofa::simulation::getSimulation()->updateVisual(sofa);
        auto * sofa = getThis()->getSofaObject();
        sofa::simulation::UpdateVisualContextVisitor vup( &m_vparams);
        vup.execute ( sofa );

        flag->set<sofa::core::visual::VisualParams>(&m_vparams);
    }

//     void draw(const gl::DisplayFlag * /*cam*/) override {
//         auto * sofa = getThis()->getSofaObject();

//         //declared visual params in function
// //        sofa::core::visual::VisualParams vp;
//         m_vparams.pass() = sofa::core::visual::VisualParams::Std;
//         sofa::simulation::VisualDrawVisitor vdv( &m_vparams );
//     //    vdv.setTags(this->getTags());
//         vdv.execute ( sofa );
//     }

//     void drawTransparent(const gl::DisplayFlag * /*cam*/) override {
//         auto * sofa = getThis()->getSofaObject();
//         m_vparams.pass() = sofa::core::visual::VisualParams::Transparent;
//         sofa::simulation::VisualDrawVisitor vdvt( &m_vparams );
//         vdvt.execute ( sofa );
//     }

//     void postDraw(const gl::DisplayFlag * /*cam*/) override {
// //        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();

// //        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
// //            v->bwdDraw(&m_vparams);
// //        }



//         auto * sofa = getThis()->getSofaObject();
//         sofa::simulation::VisualUpdateVisitor vup2( &m_vparams);
//         vup2.execute ( sofa );
//     }

    static sofa::gl::DrawToolGL * getDrawTools() {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }

private:

    sofa::core::visual::VisualParams m_vparams;
};

}
