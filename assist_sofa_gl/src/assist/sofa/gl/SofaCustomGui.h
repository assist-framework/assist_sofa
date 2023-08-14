#pragma once

#include <assist/core/type/Vec.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLRenderingMenuFactory.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

class SofaCustomGui : public gl::LeftPaneGLMenu {
public:

    SofaCustomGui()
    {}

    virtual ~SofaCustomGui() {
        core::helper::Scheduler::removeScheduler(this);
    }

    void draw_menu(gl::GLRenderingFrame *) override {
        bool animating = core::helper::Scheduler::hasSchedulingData(this);

        if (animating) {
            if (ImGui::Button("Stop")) {
                core::helper::Scheduler::removeScheduler(this);
            }
        } else {
            if (ImGui::Button("Animate")) {
                core::helper::Scheduler::addScheduler(this, "Animate", std::bind(&SofaCustomGui::step,this));
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Step")) {
            step();
        }
    }

    void step() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
                sofa::simulation::getSimulation()->animate(root->getRoot().get(),
                                                           root->getRoot()->getDt());
            }
        }
    }
};

}
