#pragma once

#include <assist/gl/interaction/BaseInteraction.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/type/Vec.h>
#include <sofa/simulation/Visitor.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/ExecParams.h>
#include <GL/glew.h>
#include <GL/gl.h>
#include <assist/gl/GLContext.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <sofa/core/behavior/BaseForceField.h>
#include <sofa/core/visual/VisualParams.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/imgui.h>
#include <sofa/core/MechanicalParams.h>
#include <assist/core/model/InternalData.h>
#include <assist/sofa/MouseForceField.h>

namespace assist::sofaplugin {

class SofaSpringInteraction : public gl::BaseInteraction, public core::ParametricContainer {
public:

    std::string getClassName() const { return "SofaSpring"; }

    const std::vector<std::shared_ptr<core::BaseParameter> > & getCameraParams() const { return getParams(); }

    void mouseLeftPressed(int x, int y) override {
        auto root = getRoot();
        if(root) {
            MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
            interaction->findFF();
            update_picking_org(interaction, x, y);
            interaction->add_picking_to_sofa();
        }
    }

    void mouseRightPressed(int /*x*/, int /*y*/) override {
//        m_mouse_forcefield->removeFromSofa();
    }

    void mouseLeftReleased() override {
        auto root = getRoot();
        if(root) {
            MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
            if (interaction->hasPickedState())
                interaction->removeFromSofa();

        }
    }

    void mouseRightReleased() override {
    }

    void mouseMoveEvent(int x, int y) override {
        auto root = getRoot();
        if(root) {
            MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
            update_picking_org(interaction, x,y);
        }
    }

    void wheelEvent(double ,bool ) override {}

    void update_picking_org(MouseSofaInteraction::SPtr interaction, int x, int y) {
        Mat4x4d viewmatrix;
        Mat4x4d projmatrix;
        GLint viewport[4];


        glGetDoublev(GL_PROJECTION_MATRIX, projmatrix.data());
        glGetDoublev(GL_MODELVIEW_MATRIX, viewmatrix.data());
        glGetIntegerv( GL_VIEWPORT, viewport );

        interaction->update_picking_org(x, y,viewport[2],viewport[3],viewmatrix,projmatrix);
    }

private:

    core::DataNode<SofaRoot>::SPtr getRoot() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (core::DataNode<SofaRoot>::SPtr root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
                return root;
            }
        }
        return NULL;
    }

};

}
