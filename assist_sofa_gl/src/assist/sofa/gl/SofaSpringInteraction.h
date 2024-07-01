//#pragma once

//#include <assist/gl/interaction/BaseInteraction.h>
//#include <sofa/core/behavior/BaseMechanicalState.h>
//#include <sofa/type/Vec.h>
//#include <sofa/simulation/Visitor.h>
//#include <sofa/simulation/Node.h>
//#include <sofa/core/ExecParams.h>
//#include <GL/glew.h>
//#include <GL/gl.h>
//#include <assist/gl/GLContext.h>
//#include <assist/sofaplugin/SofaRoot.h>
//#include <sofa/core/behavior/BaseForceField.h>
//#include <sofa/core/visual/VisualParams.h>
//#include <assist/visual/window/ImguiWindow.h>
//#include <assist/visual/imgui.h>
//#include <sofa/core/MechanicalParams.h>
//#include <assist/core/model/InternalData.h>
//#include <assist/sofa/MouseForceField.h>

//namespace assist::sofaplugin {

//class SofaSpringInteraction : public gl::BaseInteraction {
//public:

//    void mouseLeftPressed(int x, int y) override {
//        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
//            auto root = getRoot();
//            if(root) {
//                MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
//                interaction->findFF();
//                update_picking_org(interaction, x, y);
//                interaction->add_picking_to_sofa();
//            }
//        } else if (getContext()->getCamera()) {
//            getContext()->getCamera()->mouseLeftPressed(x,y);
//        }
//    }

//    void mouseRightPressed(int x, int y) override {
//        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
////        m_mouse_forcefield->removeFromSofa();

//        } else if (getContext()->getCamera()) {
//            getContext()->getCamera()->mouseRightPressed(x,y);
//        }
//    }

//    void mouseLeftReleased() override {
//        auto root = getRoot();
//        if(root) {
//            MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
//            if (interaction->hasPickedState()) interaction->removeFromSofa();
//            else getContext()->getCamera()->mouseLeftReleased();
//        }
//    }

//    void mouseRightReleased() override {
//        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {

//        } else if (getContext()->getCamera()) {
//            getContext()->getCamera()->mouseRightReleased();
//        }
//    }

//    void mouseMoveEvent(int x, int y) override {
//        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
//            auto root = getRoot();
//            if(root) {
//                MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<MouseSofaInteraction>();
//                update_picking_org(interaction, x,y);
//            }
//        } else if (getContext()->getCamera()) {
//            getContext()->getCamera()->mouseMoveEvent(x,y);
//        }
//    }

//    virtual void wheelEvent(double delta,bool ctrlPressed) {
//        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {

//        } else if (getContext()->getCamera()) {
//            getContext()->getCamera()->wheelEvent(delta,ctrlPressed);
//        }
//    }

//    void update_picking_org(MouseSofaInteraction::SPtr interaction, int x, int y) {
//        Mat4x4d viewmatrix(getContext()->getCamera()->getModelViewMatrix());
//        Mat4x4d projmatrix(getContext()->getCamera()->getProjectionMatrix());
//        GLint * viewport = getContext()->getCamera()->getViewPort();

//        interaction->update_picking_org(x, y,viewport[2],viewport[3],viewmatrix,projmatrix);
//    }

//private:

//    core::DataNode<SofaRoot>::SPtr getRoot() {
//        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
//            if (core::DataNode<SofaRoot>::SPtr root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
//                return root;
//            }
//        }
//        return NULL;
//    }

//};

//}
