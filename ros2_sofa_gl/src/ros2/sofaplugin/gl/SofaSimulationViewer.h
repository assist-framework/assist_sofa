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

class DataViewerSofa {
public:

    DataViewerSofa() {
        for (unsigned i=0;i<N_VISUAL_FLAG;i++) m_display[i] = false;
        m_display[VisualModels] = true;
    }

    friend std::istream& operator >> ( std::istream& in, DataViewerSofa & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const DataViewerSofa & ) { return out; }

    typedef enum {
        All,
        Visual,
        VisualModels,
        Behavior,
        BehaviorModels,
        ForceFields,
        InteractionForceFields,
        Collision,
        CollisionModels,
        BoundingCollisionModels,
        Mapping,
        Mappings,
        MechanicalMappings,
        Options,
        AdvancedRendering,
        WireFrame,
        Normals,
        N_VISUAL_FLAG,
    } VISUAL_FLAG;


    bool isVisualActive(unsigned flag) const {
        return m_display[flag];
    }

    void setVisualFlag(unsigned flag,bool val) const {
        m_display[flag] = val;
    }

private:
    mutable bool m_display[N_VISUAL_FLAG];

};

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    Data<DataViewerSofa> d_viewer;

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation)
    , d_viewer(initData(&d_viewer,"View","View flags of sofa")) {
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

    void draw(SofaSimulation * simu, const flow::gl::VisualParams * /*flag*/) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

        ros2::flow::helper::Scheduler::lock();

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);

        sofa::core::visual::VisualParams * vp = &m_vparams;

        vp->drawTool() = &m_drawTools;
        vp->displayFlags().setShowAll(d_viewer.getValue().isVisualActive(DataViewerSofa::All));
        vp->displayFlags().setShowVisual(d_viewer.getValue().isVisualActive(DataViewerSofa::Visual));
        vp->displayFlags().setShowVisualModels(d_viewer.getValue().isVisualActive(DataViewerSofa::VisualModels));
        vp->displayFlags().setShowBehavior(d_viewer.getValue().isVisualActive(DataViewerSofa::Behavior));
        vp->displayFlags().setShowBehaviorModels(d_viewer.getValue().isVisualActive(DataViewerSofa::BehaviorModels));
        vp->displayFlags().setShowForceFields(d_viewer.getValue().isVisualActive(DataViewerSofa::ForceFields));
        vp->displayFlags().setShowInteractionForceFields(d_viewer.getValue().isVisualActive(DataViewerSofa::InteractionForceFields));
        vp->displayFlags().setShowCollision(d_viewer.getValue().isVisualActive(DataViewerSofa::Collision));
        vp->displayFlags().setShowCollisionModels(d_viewer.getValue().isVisualActive(DataViewerSofa::CollisionModels));
        vp->displayFlags().setShowBoundingCollisionModels(d_viewer.getValue().isVisualActive(DataViewerSofa::BoundingCollisionModels));
        vp->displayFlags().setShowMapping(d_viewer.getValue().isVisualActive(DataViewerSofa::Mapping));
        vp->displayFlags().setShowMappings(d_viewer.getValue().isVisualActive(DataViewerSofa::Mappings));
        vp->displayFlags().setShowMechanicalMappings(d_viewer.getValue().isVisualActive(DataViewerSofa::MechanicalMappings));
        vp->displayFlags().setShowOptions(d_viewer.getValue().isVisualActive(DataViewerSofa::Options));
        vp->displayFlags().setShowAdvancedRendering(d_viewer.getValue().isVisualActive(DataViewerSofa::AdvancedRendering));
        vp->displayFlags().setShowWireFrame(d_viewer.getValue().isVisualActive(DataViewerSofa::WireFrame));
        vp->displayFlags().setShowNormals(d_viewer.getValue().isVisualActive(DataViewerSofa::Normals));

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

        ros2::flow::helper::Scheduler::unlock();
    }

private:
    sofa::gl::DrawToolGL m_drawTools;
    mutable sofa::core::visual::VisualParams m_vparams;
};

}
