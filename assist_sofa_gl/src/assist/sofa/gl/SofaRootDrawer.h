#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/component/visual/VisualModelImpl.h>
#include <sofa/gl/DrawToolGL.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/simulation/UpdateMappingEndEvent.h>

namespace assist::sofaplugin {

class SofaDisplayFlag : public core::InternalDataContainer::InternalData {
public:

    typedef std::shared_ptr<SofaDisplayFlag> SPtr;
    typedef std::shared_ptr<SofaDisplayFlag> WPtr;

    bool getFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        if (it==m_flags.cend()) return false;
        return it->second;
    }

    void setFlag(const std::string & str,bool v) {
        m_flags[str] = v;
    }

    bool hasFlag(const std::string & str) const {
        auto it = m_flags.find(str);
        return it!=m_flags.cend();
    }

    friend inline std::istream& operator>>(std::istream& in,  SofaDisplayFlag & map) {
        std::string tempVal;

        map.m_flags.clear();
        while(std::getline(in, tempVal, ' '))
        {
            map.m_flags[tempVal] = true;
        }
        return in;
    }

    friend inline std::ostream& operator<<(std::ostream& out, const SofaDisplayFlag& map) {
        for(auto item : map.m_flags)
            if(item.second)
                out<<item.first<<" ";
        return out;
    }

//    SofaDisplayFlag & operator=(const SofaDisplayFlag& m) {
//        clear();
//        for(auto it=m.cbegin();it!=m.cend();it++) {
//            (*this)[it->first] = it->second;
//        }
//        return *this;
//    }

private:
    std::map<std::string,bool> m_flags;
};

class SofaRootDrawer : public gl::VisualModel<SofaRoot> {
public:

    typedef std::shared_ptr<SofaRootDrawer> SPtr;

//    core::Params<SofaDisplayFlag> d_visualParams;

    SofaRootDrawer()
//    : d_visualParams(initParams(&d_visualParams , "VisualFlags",  "Visual Params"))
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

    inline bool getFlag(SofaDisplayFlag::SPtr sofa, const std::string & str) {
//        const SofaDisplayFlag & flags = d_visualParams.getValue();
//        if (flags.hasFlag(str)) return flags.getFlag(str);
//        else
        return sofa->getFlag(str);
    }

    void computeBBox(assist::gl::BoundingBox & bbox) override {
//        sofa::simulation::VisualComputeBBoxVisitor vv(sofa::core::ExecParams::defaultInstance());
//        auto * sofa = getThis()->getSofaObject();
//        vv.execute ( sofa );

        const auto & bbox_sofa = getThis()->getSofaObject()->f_bbox.getValue();
        if (bbox_sofa.isValid()) {
            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
        }
//        std::cout << Vector3(vv.minBBox) << " " << Vector3(vv.maxBBox) << std::endl;
    }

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

    void preDraw(gl::DisplayFlag * flag) override {
//        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

        SofaDisplayFlag::SPtr sofa_flag = flag->get_or_create<SofaDisplayFlag>();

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


        m_vparams.displayFlags().setShowAll(getFlag(sofa_flag,"showAll"));
        m_vparams.displayFlags().setShowVisual(getFlag(sofa_flag,"showVisual"));
        m_vparams.displayFlags().setShowVisualModels(getFlag(sofa_flag,"showVisualModels"));

        m_vparams.displayFlags().setShowBehavior(getFlag(sofa_flag,"showBehavior"));
        m_vparams.displayFlags().setShowBehaviorModels(getFlag(sofa_flag,"showBehaviorModels"));
        m_vparams.displayFlags().setShowForceFields(getFlag(sofa_flag,"showForceFields"));
        m_vparams.displayFlags().setShowInteractionForceFields(getFlag(sofa_flag,"showInteractionForceFields"));

        m_vparams.displayFlags().setShowCollision(getFlag(sofa_flag,"showCollision"));
        m_vparams.displayFlags().setShowCollisionModels(getFlag(sofa_flag,"showCollisionModels"));
        m_vparams.displayFlags().setShowBoundingCollisionModels(getFlag(sofa_flag,"showBoundingCollisionModels"));
        m_vparams.displayFlags().setShowDetectionOutputs(getFlag(sofa_flag,"showDetectionOutputs"));

        m_vparams.displayFlags().setShowMapping(getFlag(sofa_flag,"showMapping"));
        m_vparams.displayFlags().setShowMappings(getFlag(sofa_flag,"showMappings"));
        m_vparams.displayFlags().setShowMechanicalMappings(getFlag(sofa_flag,"showMechanicalMappings"));
        m_vparams.displayFlags().setShowOptions(getFlag(sofa_flag,"showOptions"));

        m_vparams.displayFlags().setShowAdvancedRendering(getFlag(sofa_flag,"showAdvancedRendering"));
        m_vparams.displayFlags().setShowWireFrame(getFlag(sofa_flag,"showWireFrame"));
        m_vparams.displayFlags().setShowNormals(getFlag(sofa_flag,"showNormals"));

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
    }

    void draw(gl::DisplayFlag * /*cam*/) override {
        auto * sofa = getThis()->getSofaObject();

        //declared visual params in function
//        sofa::core::visual::VisualParams vp;
        m_vparams.pass() = sofa::core::visual::VisualParams::Std;
        sofa::simulation::VisualDrawVisitor vdv( &m_vparams );
    //    vdv.setTags(this->getTags());
        vdv.execute ( sofa );



    }

    void drawTransparent(gl::DisplayFlag * /*cam*/) override {
        auto * sofa = getThis()->getSofaObject();
        m_vparams.pass() = sofa::core::visual::VisualParams::Transparent;
        sofa::simulation::VisualDrawVisitor vdvt( &m_vparams );
        vdvt.execute ( sofa );
    }

    void postDraw(gl::DisplayFlag * /*cam*/) override {
//        sofa::core::objectmodel::BaseObject * sofa = getThis()->getSofaObject();

//        if (sofa::core::visual::VisualModel * v = dynamic_cast<sofa::core::visual::VisualModel*>(sofa)) {
//            v->bwdDraw(&m_vparams);
//        }



        auto * sofa = getThis()->getSofaObject();
        sofa::simulation::VisualUpdateVisitor vup2( &m_vparams);
        vup2.execute ( sofa );
    }

    static sofa::gl::DrawToolGL * getDrawTools() {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }

private:

    sofa::core::visual::VisualParams m_vparams;
};

}
