#pragma once


#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/gl/DrawToolGL.h>
#include <GL/gl.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/sofaplugin/gl/DisplayFlags.h>

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    Data<DisplayFlags> d_params;

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation)
    , d_params(initData(&d_params , "params",  "Visual Params")) {
        sofa::core::visual::VisualParams * vp = sofa::core::visual::VisualParams::defaultInstance();

        vp->displayFlags().setShowVisualModels(true);

        vp->drawTool() = &m_drawTools;
        vp->setSupported(sofa::core::visual::API_OpenGL);
    }

    void computeBBox(SofaSimulation * simu, flow::gl::BoundingBox * bbox) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

        root->execute<sofa::simulation::UpdateBoundingBoxVisitor>(sofa::core::ExecParams::defaultInstance());
        bbox->include(root->f_bbox.getValue().minBBox());
        bbox->include(root->f_bbox.getValue().maxBBox());
    }

//    void initVisual(SofaSimulation * simu) override {
////////        std::cout << "INIT " << std::endl;

////////        auto root = simu->getRoot();

////////        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
////////        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
////////        root->execute(pe);
//        auto root = simu->getRoot();
//        if (root == NULL) return;

////        sofa::simulation::getSimulation()->init(root.get());
////        sofa::simulation::getSimulation()->initTextures(root.get());
//    }

    void draw(SofaSimulation * simu) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

//        ros2::flow::helper::Scheduler::lock();

//        glEnableClientState(GL_VERTEX_ARRAY);
//        glEnableClientState(GL_COLOR_ARRAY);


        sofa::core::visual::VisualParams * vp = sofa::core::visual::VisualParams::defaultInstance();

        const DisplayFlags & flags = d_params.getValue();

        vp->drawTool() = &m_drawTools;
        vp->displayFlags().setShowAll(flags.isVisualActive(DisplayFlags::All));
        vp->displayFlags().setShowVisual(flags.isVisualActive(DisplayFlags::Visual));
        vp->displayFlags().setShowVisualModels(flags.isVisualActive(DisplayFlags::VisualModels));
        vp->displayFlags().setShowBehavior(flags.isVisualActive(DisplayFlags::Behavior));
        vp->displayFlags().setShowBehaviorModels(flags.isVisualActive(DisplayFlags::BehaviorModels));
        vp->displayFlags().setShowForceFields(flags.isVisualActive(DisplayFlags::ForceFields));
        vp->displayFlags().setShowInteractionForceFields(flags.isVisualActive(DisplayFlags::InteractionForceFields));
        vp->displayFlags().setShowCollision(flags.isVisualActive(DisplayFlags::Collision));
        vp->displayFlags().setShowCollisionModels(flags.isVisualActive(DisplayFlags::CollisionModels));
        vp->displayFlags().setShowBoundingCollisionModels(flags.isVisualActive(DisplayFlags::BoundingCollisionModels));
        vp->displayFlags().setShowMapping(flags.isVisualActive(DisplayFlags::Mapping));
        vp->displayFlags().setShowMappings(flags.isVisualActive(DisplayFlags::Mappings));
        vp->displayFlags().setShowMechanicalMappings(flags.isVisualActive(DisplayFlags::MechanicalMappings));
        vp->displayFlags().setShowOptions(flags.isVisualActive(DisplayFlags::Options));
        vp->displayFlags().setShowAdvancedRendering(flags.isVisualActive(DisplayFlags::AdvancedRendering));
        vp->displayFlags().setShowWireFrame(flags.isVisualActive(DisplayFlags::WireFrame));
        vp->displayFlags().setShowNormals(flags.isVisualActive(DisplayFlags::Normals));

//        auto objects = root->getTreeObjects();
//        for (unsigned i=0;i<objects.size();i++) {
////            std::cout << objects[i]->getName() << std::endl;
//            objects[i]->draw(&vp);
//        }

//        sofa::simulation::getSimulation()->updateVisual( root.get() );
//        std::

        root->execute<sofa::simulation::UpdateVisualContextVisitor>(vp);

        root->execute<sofa::simulation::VisualInitVisitor>(sofa::core::ExecParams::defaultInstance());
        // Do a visual update now as it is not done in load() anymore
        /// \todo Separate this into another method?
        root->execute<sofa::simulation::VisualUpdateVisitor>(sofa::core::ExecParams::defaultInstance());


        vp->pass() = sofa::core::visual::VisualParams::Std;
        sofa::simulation::VisualDrawVisitor vdv( vp );
        root->executeVisitor(&vdv);

        vp->pass() = sofa::core::visual::VisualParams::Transparent;
        sofa::simulation::VisualDrawVisitor vdvt( vp );
        root->executeVisitor(&vdvt);

//        sofa::simulation::getSimulation()->updateVisual(root.get());

//        sofa::simulation::getSimulation()->draw(vp, root.get());

//        ros2::flow::helper::Scheduler::unlock();
    }

private:
    sofa::gl::DrawToolGL m_drawTools;
//    mutable sofa::core::visual::VisualParams m_vparams;
};

}
