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

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation) {
        m_vparams.displayFlags().setShowVisualModels(true);

        m_vparams.drawTool() = &m_drawTools;
        m_vparams.setSupported(sofa::core::visual::API_OpenGL);
    }

    void computeBBox(SofaSimulation * simu, flow::gl::BoundingBox * bbox) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

        root->execute<sofa::simulation::UpdateBoundingBoxVisitor>(sofa::core::ExecParams::defaultInstance());
        bbox->include(root->f_bbox.getValue().minBBox());
        bbox->include(root->f_bbox.getValue().maxBBox());
    }

//    void initVisual(SofaSimulation * simu) override {
//////        std::cout << "INIT " << std::endl;

//////        auto root = simu->getRoot();

//////        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
//////        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
//////        root->execute(pe);
////        auto root = simu->getRoot();
////        if (root == NULL) return;

//////        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
//////        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
//////        root->execute(pe);

//////        sofa::simulation::getSimulation()->init(root.get());
////        sofa::simulation::getSimulation()->initTextures(root.get());
//    }

    void draw(SofaSimulation * simu, const flow::gl::VisualParams * flag) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

//        ros2::flow::helper::Scheduler::lock();

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);

        sofa::core::visual::VisualParams * vp = &m_vparams;

        vp->drawTool() = &m_drawTools;
        vp->displayFlags().setShowAll(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::All));
        vp->displayFlags().setShowVisual(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Visual));
        vp->displayFlags().setShowVisualModels(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::VisualModels));
        vp->displayFlags().setShowBehavior(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Behavior));
        vp->displayFlags().setShowBehaviorModels(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::BehaviorModels));
        vp->displayFlags().setShowForceFields(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::ForceFields));
        vp->displayFlags().setShowInteractionForceFields(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::InteractionForceFields));
        vp->displayFlags().setShowCollision(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Collision));
        vp->displayFlags().setShowCollisionModels(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::CollisionModels));
        vp->displayFlags().setShowBoundingCollisionModels(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::BoundingCollisionModels));
        vp->displayFlags().setShowMapping(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Mapping));
        vp->displayFlags().setShowMappings(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Mappings));
        vp->displayFlags().setShowMechanicalMappings(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::MechanicalMappings));
        vp->displayFlags().setShowOptions(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Options));
        vp->displayFlags().setShowAdvancedRendering(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::AdvancedRendering));
        vp->displayFlags().setShowWireFrame(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::WireFrame));
        vp->displayFlags().setShowNormals(flag->displayFlags().isVisualActive(flow::gl::DisplayFlags::Normals));

//        auto objects = root->getTreeObjects();
//        for (unsigned i=0;i<objects.size();i++) {
////            std::cout << objects[i]->getName() << std::endl;
//            objects[i]->draw(&vp);
//        }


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
    mutable sofa::core::visual::VisualParams m_vparams;
};

}
