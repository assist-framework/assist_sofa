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

namespace std {

inline std::istream& operator>>(std::istream& in, std::map<std::string,bool> & ) { return in;}

inline std::ostream& operator<<(std::ostream& out, const std::map<std::string,bool>& ) { return out; }

}

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    Data<std::map<std::string,bool> > d_params;

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation)
    , d_params(initData(&d_params , "params",  "Visual Params")) {
        sofa::core::visual::VisualParams * vp = sofa::core::visual::VisualParams::defaultInstance();

        vp->displayFlags().setShowVisualModels(true);

        vp->drawTool() = &m_drawTools;
        vp->setSupported(sofa::core::visual::API_OpenGL);

        std::map<std::string,bool> & flags = *d_params.beginEdit();
        flags["showAll"] = false;
        flags["showVisual"] = true;
        flags["showVisualModels"] = false;
        flags["showBehavior"] = false;
        flags["showBehaviorModels"] = false;
        flags["showForceFields"] = false;
        flags["showInteractionForceFields"] = false;
        flags["showCollision"] = false;
        flags["showCollisionModels"] = false;
        flags["showBoundingCollisionModels"] = false;
        flags["showMapping"] = false;
        flags["showMappings"] = false;
        flags["showMechanicalMappings"] = false;
        flags["showOptions"] = false;
        flags["showAdvancedRendering"] = false;
        flags["showWireFrame"] = false;
        flags["showNormals"] = false;
        d_params.endEdit();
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

    bool getFlag(const std::string & str) {
        const std::map<std::string,bool> & flags = d_params.getValue();
        auto it = flags.find(str);
        if (it==flags.cend()) return false;
        return it->second;
    }

    void draw(SofaSimulation * simu) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

//        ros2::flow::helper::Scheduler::lock();

//        glEnableClientState(GL_VERTEX_ARRAY);
//        glEnableClientState(GL_COLOR_ARRAY);


        sofa::core::visual::VisualParams * vp = sofa::core::visual::VisualParams::defaultInstance();



        vp->drawTool() = &m_drawTools;
        vp->displayFlags().setShowAll(getFlag("showAll"));
        vp->displayFlags().setShowVisual(getFlag("showVisual"));
        vp->displayFlags().setShowVisualModels(getFlag("showVisualModels"));
        vp->displayFlags().setShowBehavior(getFlag("showBehavior"));
        vp->displayFlags().setShowBehaviorModels(getFlag("showBehaviorModels"));
        vp->displayFlags().setShowForceFields(getFlag("showForceFields"));
        vp->displayFlags().setShowInteractionForceFields(getFlag("showInteractionForceFields"));
        vp->displayFlags().setShowCollision(getFlag("showCollision"));
        vp->displayFlags().setShowCollisionModels(getFlag("showCollisionModels"));
        vp->displayFlags().setShowBoundingCollisionModels(getFlag("showBoundingCollisionModels"));
        vp->displayFlags().setShowMapping(getFlag("showMapping"));
        vp->displayFlags().setShowMappings(getFlag("showMappings"));
        vp->displayFlags().setShowMechanicalMappings(getFlag("showMechanicalMappings"));
        vp->displayFlags().setShowOptions(getFlag("showOptions"));
        vp->displayFlags().setShowAdvancedRendering(getFlag("showAdvancedRendering"));
        vp->displayFlags().setShowWireFrame(getFlag("showWireFrame"));
        vp->displayFlags().setShowNormals(getFlag("showNormals"));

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
