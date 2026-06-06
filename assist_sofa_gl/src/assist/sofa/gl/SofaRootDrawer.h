#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/camera/BaseCamera.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/RequiredPlugin.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/simulation/UpdateMappingEndEvent.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/simulation/VectorOperations.h>
#include <sofa/core/behavior/MultiVec.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/sofa/gl/SofaDisplayFlag.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class SofaRootDrawer : public gl::VisualModel<SofaRoot> {
public:

    typedef std::shared_ptr<SofaRootDrawer> SPtr;

    // core::Params<SofaDisplayFlag> d_visualParams;

    SofaRootDrawer(SofaRoot * p)
    : gl::VisualModel<SofaRoot>(p)
   // , d_visualParams(_init("VisualFlags",  "Visual Params"))
    {}

//     inline bool getFlag(SofaDisplayFlag::SPtr sofa, const std::string & str) {
// //        const SofaDisplayFlag & flags = d_visualParams.getValue();
// //        if (flags.hasFlag(str)) return flags.getFlag(str);
// //        else
//         return sofa->getFlag(str);
//     }

    Iterable<BaseVisualModel> getChilds() override {
        auto res = core::makeMultiIterable<BaseVisualModel>();

        res.addFilter(m_object->getSofaObject()->child,[](auto sofa) -> BaseVisualModel * {
            auto assist = sofaplugin::toAssistNode(sofa);
            if (! assist) return NULL;
            return assist::gl::to_gl(assist);
        });

        res.addFilter(m_object->getSofaObject()->object,[](auto sofa) -> BaseVisualModel * {
            auto assist = sofaplugin::toAssistObject(sofa);
            if (! assist) return NULL;
            return assist::gl::to_gl(assist);
        });

        return res;

//        for(auto it = m_object->getSofaObject()->child.begin(); it!=m_object->getSofaObject()->child.end(); ++it) {
//            auto assist = sofaplugin::toAssistNode(*it);
//            if (! assist) continue;
//            auto w = assist->internalData().get<BaseVisualModel>();
//            if (w==NULL) {
//                auto widget = gl::VisualFactory::invoke(assist,this);
//                if (widget != NULL) {
//                    assist->internalData().set<BaseVisualModel>(std::shared_ptr<BaseVisualModel>(widget));
//                }
//            }
//        }

//        for(auto it = m_object->getSofaObject()->object.begin(); it!=m_object->getSofaObject()->object.end(); ++it) {
//            auto assist = sofaplugin::toAssistObject(*it);
//            auto w = assist->internalData().get<BaseVisualModel>();
//            if (w==NULL) {
//                auto widget = gl::VisualFactory::invoke(assist,this);
//                if (widget != NULL) {
//                    assist->internalData().set<BaseVisualModel>(std::shared_ptr<BaseVisualModel>(widget));
//                }
//            }
//        }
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

    void init(gl::VisualFlags * flag) override {
        flag->get<SofaDisplayFlag>();
        // f->update_sofa_params();

        sofa::simulation::VisualInitVisitor vv(sofa::core::visual::VisualParams::defaultInstance());
        auto * sofa = getThis()->getSofaObject();
        vv.execute ( sofa );

        // sofa::simulation::VisualUpdateVisitor vup2( f->getVParams());
        // vup2.execute ( sofa );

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

    void preDraw(gl::VisualFlags * flag) override {
        auto f = flag->get<SofaDisplayFlag>();
        f->update_sofa_params();

        auto * sofa = getThis()->getSofaObject();
        sofa::simulation::UpdateVisualContextVisitor vup( f->getVParams());
        vup.execute ( sofa );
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

};

}
