#pragma once


#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <sofa/gl/DrawToolGL.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/GLContext.h>

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/core/visual/VisualLoop.h>
#include <GL/gl.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/core/visual/VisualManager.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/core/helper/Scheduler.h>

namespace std {

inline std::istream& operator>>(std::istream& in, std::map<std::string,bool> & map)
{
    std::string tempVal;

    while(std::getline(in, tempVal, ' '))
    {
        map[tempVal] = true;
    }
    return in;
}

inline std::ostream& operator<<(std::ostream& out, const std::map<std::string,bool>& map)
{
    for(auto item : map)
        if(item.second)
            out<<item.first<<" ";
    return out;
}

}

namespace assist::sofaplugin {

class SofaSimulationViewer : public gl::VisualModel<core::BaseTDataContainer<DataSofaSimulation> > {
public:

    core::Params<std::map<std::string,bool> > d_params;

    SofaSimulationViewer(core::InternalDataOwner * simu)
    : assist::gl::VisualModel<core::BaseTDataContainer<DataSofaSimulation> >(simu)
    , m_initVisual(false)
	, m_oldRoot(NULL)
    , d_params(initParams(&d_params , "params",  "Visual Params")) {
        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

        vparams->drawTool() = &m_drawTools;
        vparams->setSupported(sofa::core::visual::API_OpenGL);

        std::map<std::string,bool> & flags = d_params.beginEdit();

        if(!flagExists(std::string("showVisualModels")))
            flags["showVisualModels"] = false;
        if(!flagExists(std::string("showBehaviorModels")))
            flags["showBehaviorModels"] = false;
        if(!flagExists(std::string("showForceFields")))
            flags["showForceFields"] = false;
        if(!flagExists(std::string("showInteractionForceFields")))
            flags["showInteractionForceFields"] = false;
        if(!flagExists(std::string("showCollisionModels")))
            flags["showCollisionModels"] = false;
        if(!flagExists(std::string("showBoundingCollisionModels")))
            flags["showBoundingCollisionModels"] = false;
        if(!flagExists(std::string("showVisualMappings")))
            flags["showVisualMappings"]   = false;
        if(!flagExists(std::string("showMechanicalMappings")))
            flags["showMechanicalMappings"] = false;
        if(!flagExists(std::string("showOptions")))
            flags["showOptions"]   = false;
        if(!flagExists(std::string("showAdvancedRendering")))
            flags["showAdvancedRendering"] = false;
        if(!flagExists(std::string("showWireFrame")))
            flags["showWireFrame"] = false;
        if(!flagExists(std::string("showNormals")))
            flags["showNormals"]   = false;
        d_params.endEdit();
    }

	virtual void computeBBox(assist::gl::BoundingBox & bbx) override
	{
		core::BaseTDataContainer<DataSofaSimulation> * simu = getThis();

		auto root = simu->getValue().getRoot();
		if (root == NULL) return;

		root->execute<sofa::simulation::UpdateBoundingBoxVisitor>(sofa::core::ExecParams::defaultInstance());
		bbx.include(root->f_bbox.getValue().minBBox());
		bbx.include(root->f_bbox.getValue().maxBBox());
	}


    void computeBBox(gl::BaseCamera * cam) override {
		computeBBox(cam->getContext()->getBBox());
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

    bool flagExists(const std::string & str) {
        std::map<std::string,bool> & flags = d_params.beginEdit();
        return flags.find(str)!=flags.cend();
    }

    void draw(core::BaseTDataContainer<DataSofaSimulation> * simu, gl::BaseCamera * /*cam*/) override {
        auto root = simu->getValue().getRoot();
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



//        glClearDepth(1.0);
        if(!glIsEnabled(GL_LIGHTING))
            glEnable(GL_LIGHTING);
        if(!glIsEnabled(GL_DEPTH_TEST))
            glEnable(GL_DEPTH_TEST) ;


        glShadeModel(GL_SMOOTH);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        glColor4f(1, 1, 1, 1);
        glDisable(GL_COLOR_MATERIAL);

        if(simu->getValue().getDirty() || !m_initVisual)
		{
			sofa::simulation::getSimulation()->initTextures(root.get());
			m_initVisual = true;
            simu->getValue().setDirty(false);
		}
		sofa::simulation::getSimulation()->updateVisual(root.get());


		vparams->update();
		sofa::core::ExecParams* params = sofa::core::execparams::defaultInstance();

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
    sofa::simulation::Node * m_oldRoot;
//    mutable sofa::core::visual::VisualParams m_vparams;
};

}
