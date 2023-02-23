#pragma once


#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/sofaplugin/data/SofaSimulation.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/gl/DrawToolGL.h>
#include <sofa/core/visual/VisualLoop.h>
#include <GL/gl.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/core/visual/VisualManager.h>
#include <ros2/flow/helper/Scheduler.h>

namespace std {

inline std::istream& operator>>(std::istream& in, std::map<std::string,bool> & ) { return in;}

inline std::ostream& operator<<(std::ostream& out, const std::map<std::string,bool>& ) { return out; }

}

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<DataSofaSimulation> {
public:

    flow::Params<std::map<std::string,bool> > d_params;

    SofaSimulationViewer(ros2::flow::BaseDataContainer * simulation)
    : flow::gl::VisualModel<DataSofaSimulation>(simulation)
    , m_initVisual(false)
    , d_params(initParams(&d_params , "params",  "Visual Params")) {
        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

        vparams->displayFlags().setShowVisualModels(true);

        vparams->drawTool() = &m_drawTools;
        vparams->setSupported(sofa::core::visual::API_OpenGL);

        std::map<std::string,bool> & flags = d_params.beginEdit();
//        flags["showAll"] = false;
//        flags["showVisual"] = true;
        flags["showVisualModels"] = true;
//        flags["showBehavior"] = false;
        flags["showBehaviorModels"] = false;
//        flags["showForceFields"] = false;
        flags["showInteractionForceFields"] = false;
//        flags["showCollision"] = false;
        flags["showCollisionModels"] = false;
        flags["showBoundingCollisionModels"] = false;
//        flags["showMapping"] = false;
        flags["showMappings"] = false;
        flags["showMechanicalMappings"] = false;
//        flags["showOptions"] = false;
        flags["showAdvancedRendering"] = false;
        flags["showWireFrame"] = false;
        flags["showNormals"] = false;
        d_params.endEdit();
    }


    void computeBBox(DataSofaSimulation * simu, flow::gl::BoundingBox * bbox) override {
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


    void setFlag(const std::string & str, bool flag) {
        std::map<std::string,bool> & flags = d_params.beginEdit();
        auto it = flags.find(str);
        if (it==flags.cend()) return;
         it->second = flag;
    }


    void draw(DataSofaSimulation * simu) override {
        auto root = simu->getRoot();
        if (root == NULL) return;

		sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

		vparams->drawTool() = &m_drawTools;
		vparams->displayFlags().setShowVisualModels(getFlag("showVisualModels"));
		vparams->displayFlags().setShowBehaviorModels(getFlag("showBehaviorModels"));
		vparams->displayFlags().setShowInteractionForceFields(getFlag("showInteractionForceFields"));
		vparams->displayFlags().setShowCollisionModels(getFlag("showCollisionModels"));
		vparams->displayFlags().setShowBoundingCollisionModels(getFlag("showBoundingCollisionModels"));
		vparams->displayFlags().setShowMappings(getFlag("showMappings"));
		vparams->displayFlags().setShowMechanicalMappings(getFlag("showMechanicalMappings"));
		vparams->displayFlags().setShowAdvancedRendering(getFlag("showAdvancedRendering"));
		vparams->displayFlags().setShowWireFrame(getFlag("showWireFrame"));
		vparams->displayFlags().setShowNormals(getFlag("showNormals"));

		sofa::core::ExecParams* params = sofa::core::execparams::defaultInstance();
//		sofa::core::visual::VisualLoop* vloop = root->getVisualLoop();

//		if(vloop)
//		{
//			vloop->updateStep(params);
//			vloop->updateContextStep(vp);
//			vparams->pass() = sofa::core::visual::VisualParams::Std;
//			sofa::simulation::VisualDrawVisitor act ( vp );
////			act.setTags(this->getTags());
//			root->executeVisitor ( &act );
//			vparams->pass() = sofa::core::visual::VisualParams::Transparent;
//			sofa::simulation::VisualDrawVisitor act2 ( vp );
////			act2.setTags(this->getTags());
//			root->executeVisitor ( &act2 );
//			return;
//		}


        if (root->visualManager.empty())
        {
            vparams->pass() = sofa::core::visual::VisualParams::Std;
            sofa::simulation::VisualDrawVisitor act ( vparams );
            act.setTags(root->getTags());
            root->execute ( &act );
            vparams->pass() = sofa::core::visual::VisualParams::Transparent;
            sofa::simulation::VisualDrawVisitor act2 ( vparams );
            act2.setTags(root->getTags());
            root->execute ( &act2 );
        }
        else
        {
            sofa::simulation::Node::Sequence<sofa::core::visual::VisualManager>::iterator begin = root->visualManager.begin(), end = root->visualManager.end(), it;
            for (it = begin; it != end; ++it)
                (*it)->preDrawScene(vparams);
            bool rendered = false; // true if a manager did the rendering
            for (it = begin; it != end; ++it)
                if ((*it)->drawScene(vparams))
                {
                    rendered = true;
                    break;
                }
            if (!rendered) // do the rendering
            {
                vparams->pass() = sofa::core::visual::VisualParams::Std;

                sofa::simulation::VisualDrawVisitor act ( vparams );
                act.setTags(root->getTags());
                root->execute ( &act );
                vparams->pass() = sofa::core::visual::VisualParams::Transparent;
                sofa::simulation::VisualDrawVisitor act2 ( vparams );
                act2.setTags(root->getTags());
                root->execute ( &act2 );
            }
            sofa::simulation::Node::Sequence<sofa::core::visual::VisualManager>::reverse_iterator rbegin = root->visualManager.rbegin(), rend = root->visualManager.rend(), rit;
            for (rit = rbegin; rit != rend; ++rit)
                (*rit)->postDrawScene(vparams);
        }
//
//
//
//
//        root->execute<sofa::simulation::UpdateVisualContextVisitor>(vp);
//        root->execute<sofa::simulation::VisualInitVisitor>(params);
//        root->execute<sofa::simulation::VisualUpdateVisitor>(params);
//
//        //TODO: Make show wireframe to work
//        m_drawTools.setPolygonMode(0,getFlag("showWireFrame"));
//
//        vparams->pass() = sofa::core::visual::VisualParams::Std;
//        sofa::simulation::VisualDrawVisitor vdv( vp );
//        root->executeVisitor(&vdv);
//
//        m_drawTools.setPolygonMode(0,getFlag("showWireFrame"));
//
//        vparams->pass() = sofa::core::visual::VisualParams::Transparent;
//        sofa::simulation::VisualDrawVisitor vdvt(vp);
//        root->executeVisitor(&vdvt);


        //Update visual params
        setFlag("showVisualModels", vparams->displayFlags().getShowVisualModels());
        setFlag("showBehaviorModels", vparams->displayFlags().getShowBehaviorModels());
        setFlag("showInteractionForceFields", vparams->displayFlags().getShowInteractionForceFields());
        setFlag("showCollisionModels", vparams->displayFlags().getShowCollisionModels());
        setFlag("showBoundingCollisionModels", vparams->displayFlags().getShowBoundingCollisionModels());
        setFlag("showMappings", vparams->displayFlags().getShowMappings());
        setFlag("showMechanicalMappings", vparams->displayFlags().getShowMechanicalMappings());
        setFlag("showAdvancedRendering", vparams->displayFlags().getShowAdvancedRendering());
        setFlag("showWireFrame", vparams->displayFlags().getShowWireFrame());
        setFlag("showNormals", vparams->displayFlags().getShowNormals());

    }

private:
    sofa::gl::DrawToolGL m_drawTools;
    bool m_initVisual;
//    mutable sofa::core::visual::VisualParams m_vparams;
};

}
