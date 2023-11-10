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
#include <assist/visual/ImguiWindow.h>
#include <assist/visual/imgui.h>
#include <sofa/core/MechanicalParams.h>
#include <assist/core/model/InternalData.h>
#include <assist/sofa/MouseForceField.h>

namespace assist::sofaplugin {

class SofaSpringInteraction : public gl::BaseInteraction {
public:

    void mouseLeftPressed(int x, int y) override {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            auto root = getRoot();
            if(root) {
                MouseSofaInteraction * interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
                update_picking_org(interaction, x, y);
                interaction->add_picking_to_sofa();
            }
        } else if (getContext()->getCamera()) {
            getContext()->getCamera()->mouseLeftPressed(x,y);
        }
    }

    void mouseRightPressed(int x, int y) override {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
//        m_mouse_forcefield->removeFromSofa();

        } else if (getContext()->getCamera()) {
            getContext()->getCamera()->mouseRightPressed(x,y);
        }
    }

    void mouseLeftReleased() override {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            auto root = getRoot();
            if(root) {
                MouseSofaInteraction * interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
                interaction->removeFromSofa();
            }
        } else if (getContext()->getCamera()) {
            getContext()->getCamera()->mouseLeftReleased();
        }
    }

    void mouseRightReleased() override {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {

        } else if (getContext()->getCamera()) {
            getContext()->getCamera()->mouseRightReleased();
        }
    }

    void mouseMoveEvent(int x, int y) override {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            auto root = getRoot();
            if(root) {
                MouseSofaInteraction * interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
                update_picking_org(interaction, x,y);
            }
        } else if (getContext()->getCamera()) {
            getContext()->getCamera()->mouseMoveEvent(x,y);
        }
    }

    virtual void wheelEvent(double delta,bool ctrlPressed) {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {

        } else if (getContext()->getCamera()) {
            getContext()->getCamera()->wheelEvent(delta,ctrlPressed);
        }
    }

    void MultiplyMatrices4by4OpenGL(double *result, double *matrix1, double *matrix2) {
       result[0]=matrix1[0]*matrix2[0]+matrix1[4]*matrix2[1]+matrix1[8]*matrix2[2]+matrix1[12]*matrix2[3];
       result[4]=matrix1[0]*matrix2[4]+matrix1[4]*matrix2[5]+matrix1[8]*matrix2[6]+matrix1[12]*matrix2[7];
       result[8]=matrix1[0]*matrix2[8]+matrix1[4]*matrix2[9]+matrix1[8]*matrix2[10]+matrix1[12]*matrix2[11];
       result[12]=matrix1[0]*matrix2[12]+matrix1[4]*matrix2[13]+matrix1[8]*matrix2[14]+matrix1[12]*matrix2[15];
       result[1]=matrix1[1]*matrix2[0]+matrix1[5]*matrix2[1]+matrix1[9]*matrix2[2]+matrix1[13]*matrix2[3];
       result[5]=matrix1[1]*matrix2[4]+matrix1[5]*matrix2[5]+matrix1[9]*matrix2[6]+matrix1[13]*matrix2[7];
       result[9]=matrix1[1]*matrix2[8]+matrix1[5]*matrix2[9]+matrix1[9]*matrix2[10]+matrix1[13]*matrix2[11];
       result[13]=matrix1[1]*matrix2[12]+matrix1[5]*matrix2[13]+matrix1[9]*matrix2[14]+matrix1[13]*matrix2[15];
       result[2]=matrix1[2]*matrix2[0]+matrix1[6]*matrix2[1]+matrix1[10]*matrix2[2]+matrix1[14]*matrix2[3];
       result[6]=matrix1[2]*matrix2[4]+matrix1[6]*matrix2[5]+matrix1[10]*matrix2[6]+matrix1[14]*matrix2[7];
       result[10]=matrix1[2]*matrix2[8]+matrix1[6]*matrix2[9]+matrix1[10]*matrix2[10]+matrix1[14]*matrix2[11];
       result[14]=matrix1[2]*matrix2[12]+matrix1[6]*matrix2[13]+matrix1[10]*matrix2[14]+matrix1[14]*matrix2[15];
       result[3]=matrix1[3]*matrix2[0]+matrix1[7]*matrix2[1]+matrix1[11]*matrix2[2]+matrix1[15]*matrix2[3];
       result[7]=matrix1[3]*matrix2[4]+matrix1[7]*matrix2[5]+matrix1[11]*matrix2[6]+matrix1[15]*matrix2[7];
       result[11]=matrix1[3]*matrix2[8]+matrix1[7]*matrix2[9]+matrix1[11]*matrix2[10]+matrix1[15]*matrix2[11];
       result[15]=matrix1[3]*matrix2[12]+matrix1[7]*matrix2[13]+matrix1[11]*matrix2[14]+matrix1[15]*matrix2[15];
     }


    void update_picking_org(MouseSofaInteraction * interaction, int x, int y) {
        double * viewmatrix = getContext()->getCamera()->getModelViewMatrix();
        double * projmatrix = getContext()->getCamera()->getProjectionMatrix();
        GLint * viewport = getContext()->getCamera()->getViewPort();

        double perspective[16];

        MultiplyMatrices4by4OpenGL(perspective,projmatrix,viewmatrix);

        interaction->update_picking_org(getContext()->getCamera()->getPosition(),
                                        x, y,
                                        perspective, viewport);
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
