#pragma once

#include <sofa/gl/DrawToolGL.h>
#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/sofaplugin/SofaSimulation.h>
#include <GL/gl.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/core/visual/VisualParams.h>

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation) {
        m_init = false;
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

        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
        root->execute(pe);
    }

    void draw(SofaSimulation * simu, const flow::gl::VisualParams * /*flag*/) override {
        auto root = simu->d_simulation.getValue().getRoot();
        if (root == NULL) return;

//        if (!m_init) {

//            m_init = false;
//        }

        sofa::gl::DrawToolGL drawTools;
        sofa::core::visual::VisualParams vp;
//        vp.displayFlags().setShowAll(true);
        vp.displayFlags().setShowVisual(true);
        vp.displayFlags().setShowCollisionModels(true);
        vp.displayFlags().setShowCollision(true);
        vp.displayFlags().setShowVisualModels(true);

        vp.drawTool() = &drawTools;
        vp.setSupported(sofa::core::visual::API_OpenGL);


//        auto objects = root->getTreeObjects();
//        for (unsigned i=0;i<objects.size();i++) {
////            std::cout << objects[i]->getName() << std::endl;
//            objects[i]->draw(&vp);
//        }

        root->execute<sofa::simulation::VisualInitVisitor>(sofa::core::ExecParams::defaultInstance());
        // Do a visual update now as it is not done in load() anymore
        /// \todo Separate this into another method?
        root->execute<sofa::simulation::VisualUpdateVisitor>(sofa::core::ExecParams::defaultInstance());


        vp.pass() = sofa::core::visual::VisualParams::Std;
        sofa::simulation::VisualDrawVisitor vdv( &vp );
        root->executeVisitor(&vdv);

        vp.pass() = sofa::core::visual::VisualParams::Transparent;
        sofa::simulation::VisualDrawVisitor vdvt( &vp );
        root->executeVisitor(&vdvt);
    }

private:
    bool m_init;
};

}
