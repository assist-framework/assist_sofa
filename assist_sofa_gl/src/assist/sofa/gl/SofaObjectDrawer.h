#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>

#include <assist/sofa/SofaObject.h>
#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/gl/DrawToolGL.h>

namespace assist::sofaplugin {

class SofaObjectDrawer : public gl::VisualModel<SofaObject > {
public:

    void computeBBox(assist::gl::BoundingBox & bbox) override {
        getThis()->getSofaObject()->computeBBox(sofa::core::ExecParams::defaultInstance());

        auto bbox_sofa = getThis()->getSofaObject()->f_bbox.getValue();
        if (bbox_sofa.isValid()) {
            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
        }
    }


    void draw( gl::BaseCamera * /*cam*/) override {
        sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

        vparams->drawTool() = &m_drawTools;
        vparams->setSupported(sofa::core::visual::API_OpenGL);

//        glClearDepth(1.0);
        if(!glIsEnabled(GL_LIGHTING))
            glEnable(GL_LIGHTING);
        if(!glIsEnabled(GL_DEPTH_TEST))
            glEnable(GL_DEPTH_TEST) ;


        glShadeModel(GL_SMOOTH);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        glColor4f(1, 1, 1, 1);
        glDisable(GL_COLOR_MATERIAL);

//                sofa::simulation::getSimulation()->updateVisual(root.get());

        vparams->update();

        getThis()->getSofaObject()->draw(vparams);
    }

private:
    sofa::gl::DrawToolGL m_drawTools;
};

}
