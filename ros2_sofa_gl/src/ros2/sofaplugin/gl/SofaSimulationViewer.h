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

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation) {
        m_vparams.displayFlags().setShowVisualModels(true);

//        vp.displayFlags().setShowAll(true);
//        vp.displayFlags().setShowVisual(true);
//        vp.displayFlags().setShowCollisionModels(true);
//        vp.displayFlags().setShowCollision(true);
//        vp.displayFlags().setShowVisualModels(true);

        m_vparams.drawTool() = &m_drawTools;
        m_vparams.setSupported(sofa::core::visual::API_OpenGL);
    }

    void computeBBox(SofaSimulation * simu, flow::gl::BoundingBox * bbox) override {
        auto root = simu->d_simulation.getValue().getRoot();
        if (root == NULL) return;

        root->execute<sofa::simulation::UpdateBoundingBoxVisitor>(sofa::core::ExecParams::defaultInstance());
        bbox->include(root->f_bbox.getValue().minBBox());
        bbox->include(root->f_bbox.getValue().maxBBox());
    }

    void initVisual(SofaSimulation * simu) override {
//        std::cout << "INIT " << std::endl;

//        auto root = simu->getRoot();

//        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
//        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
//        root->execute(pe);
        auto root = simu->d_simulation.getValue().getRoot();
        if (root == NULL) return;

//        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
//        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
//        root->execute(pe);

//        sofa::simulation::getSimulation()->init(root.get());
        sofa::simulation::getSimulation()->initTextures(root.get());
    }

    void draw(SofaSimulation * simu, const flow::gl::VisualParams * /*flag*/) override {
        auto root = simu->d_simulation.getValue().getRoot();
        if (root == NULL) return;

        sofa::core::visual::VisualParams * vp = &m_vparams;

        vp->drawTool() = &m_drawTools;
        vp->displayFlags().setShowAll(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::All));
        vp->displayFlags().setShowVisual(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Visual));
        vp->displayFlags().setShowVisualModels(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::VisualModels));
        vp->displayFlags().setShowBehavior(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Behavior));
        vp->displayFlags().setShowBehaviorModels(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::BehaviorModels));
        vp->displayFlags().setShowForceFields(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::ForceFields));
        vp->displayFlags().setShowInteractionForceFields(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::InteractionForceFields));
        vp->displayFlags().setShowCollision(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Collision));
        vp->displayFlags().setShowCollisionModels(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::CollisionModels));
        vp->displayFlags().setShowBoundingCollisionModels(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::BoundingCollisionModels));
        vp->displayFlags().setShowMapping(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Mapping));
        vp->displayFlags().setShowMappings(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Mappings));
        vp->displayFlags().setShowMechanicalMappings(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::MechanicalMappings));
        vp->displayFlags().setShowOptions(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Options));
        vp->displayFlags().setShowAdvancedRendering(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::AdvancedRendering));
        vp->displayFlags().setShowWireFrame(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::WireFrame));
        vp->displayFlags().setShowNormals(simu->d_simulation.getValue().isVisualActive(DataSofaSimulation::Normals));

//        auto objects = root->getTreeObjects();
//        for (unsigned i=0;i<objects.size();i++) {
////            std::cout << objects[i]->getName() << std::endl;
//            objects[i]->draw(&vp);
//        }


//        root->execute<sofa::simulation::UpdateVisualContextVisitor>(vp);

//        root->execute<sofa::simulation::VisualInitVisitor>(sofa::core::ExecParams::defaultInstance());
//        // Do a visual update now as it is not done in load() anymore
//        /// \todo Separate this into another method?
//        root->execute<sofa::simulation::VisualUpdateVisitor>(sofa::core::ExecParams::defaultInstance());


//        vp->pass() = sofa::core::visual::VisualParams::Std;
//        sofa::simulation::VisualDrawVisitor vdv( vp );
//        root->executeVisitor(&vdv);

//        vp->pass() = sofa::core::visual::VisualParams::Transparent;
//        sofa::simulation::VisualDrawVisitor vdvt( vp );
//        root->executeVisitor(&vdvt);

        sofa::simulation::getSimulation()->updateVisual(root.get());

        sofa::simulation::getSimulation()->draw(vp, root.get());
    }

private:
    sofa::gl::DrawToolGL m_drawTools;
    mutable sofa::core::visual::VisualParams m_vparams;
};

}
