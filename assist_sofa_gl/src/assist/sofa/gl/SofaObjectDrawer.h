#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>

#include <assist/sofa/SofaObject.h>
#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>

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
        std::cout << "DRAW " << getThis()->getSofaObject()->getName() << std::endl;
        getThis()->getSofaObject()->draw(sofa::core::visual::VisualParams::defaultInstance());
    }
};

}
