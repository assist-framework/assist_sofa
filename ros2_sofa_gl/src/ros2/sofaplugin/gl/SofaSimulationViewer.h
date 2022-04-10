#pragma once

#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/sofaplugin/SofaSimulation.h>
#include <GL/gl.h>

namespace ros2::sofaplugin::gl {

class SofaSimulationViewer : public flow::gl::VisualModel<SofaSimulation> {
public:

    SofaSimulationViewer(SofaSimulation * simulation)
    : flow::gl::VisualModel<SofaSimulation>(simulation) {}

    virtual void computeBBox(SofaSimulation * /*simu*/, flow::gl::BoundingBox * /*bbox*/) override {
//        simu->
    }

    virtual void draw(SofaSimulation * /*simu*/, const flow::gl::VisualParams * /*flag*/) override {

    }


};

}
