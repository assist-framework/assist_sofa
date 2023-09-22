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
#include <assist/sofa/SofaRoot.h>
#include <sofa/core/behavior/BaseForceField.h>
#include <sofa/core/visual/VisualParams.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <assist/core/visual/imgui.h>
#include <sofa/core/MechanicalParams.h>

namespace assist::sofaplugin {


class MouseForceField : public sofa::core::behavior::BaseForceField {
public:
    SOFA_CLASS(MouseForceField,sofa::core::behavior::BaseForceField);

    sofa::core::objectmodel::Data<double> d_stiffness;

    MouseForceField(const sofa::type::Vec3d & o,const sofa::type::Vec3d & d)
    : d_stiffness(initData(&d_stiffness, 1.0, "stiffness", "stiffness of the sptring"))
    , m_picked_origin(o)
    , m_picked_dir(d)
    , m_state(NULL) {
        setName("MouseForceField");
    }

    void addForce(const sofa::core::MechanicalParams* /*mparams*/, sofa::core::MultiVecDerivId fId ) override {
        if (m_state == NULL) return;

        sofa::type::Vec3d particle(m_state->getPX(m_indice),m_state->getPY(m_indice),m_state->getPZ(m_indice));

        sofa::type::Vec3d force = m_picked_origin + m_picked_dir * dot(particle-m_picked_origin,m_picked_dir) - particle;

        m_force[m_indice*m_state->getDerivDimension() + 0] = force[0] * d_stiffness.getValue();
        m_force[m_indice*m_state->getDerivDimension() + 1] = force[1] * d_stiffness.getValue();
        m_force[m_indice*m_state->getDerivDimension() + 2] = force[2] * d_stiffness.getValue();

        m_state->addFromBuffer(fId.getId(m_state),m_force.data(),m_force.size());
    }

    void addDForce(const sofa::core::MechanicalParams* mparams, sofa::core::MultiVecDerivId dfId ) override {
        if (m_state == NULL) return;

        m_dforce[m_indice*m_state->getDerivDimension() + 0] = d_stiffness.getValue() * mparams->kFactor();
        m_dforce[m_indice*m_state->getDerivDimension() + 1] = d_stiffness.getValue() * mparams->kFactor();
        m_dforce[m_indice*m_state->getDerivDimension() + 2] = d_stiffness.getValue() * mparams->kFactor();

        m_state->addFromBuffer(dfId.getId(m_state),m_dforce.data(),m_dforce.size());
    }

    SReal getPotentialEnergy( const sofa::core::MechanicalParams* /*mparams*/) const override { return 0.0; }

    void addKToMatrix(const sofa::core::MechanicalParams* mparams, const sofa::core::behavior::MultiMatrixAccessor* matrix ) override {

    }

    void draw(const sofa::core::visual::VisualParams * vparams) {
        if (m_state) {
            sofa::type::Vec3d p(m_state->getPX(m_indice),m_state->getPY(m_indice),m_state->getPZ(m_indice));
            vparams->drawTool()->drawSphere(p, 0.5);
        }
    }

    void addToSofa(sofa::core::behavior::BaseMechanicalState * s, int i) {
        if (s == NULL) return;

        m_indice = i;

        if (m_state == s) return; // nothing to do

        m_state = s;
        m_force.clear();
        m_force.resize(m_state->getSize() * m_state->getDerivDimension());

        m_dforce.clear();
        m_dforce.resize(m_state->getSize() * m_state->getDerivDimension());

        if (this->getContext() == NULL) {
            m_state->getContext()->addObject(this);
        } else if (this->getContext() != m_state->getContext()) {
            this->getContext()->removeObject(this);
            m_state->getContext()->addObject(this);
        }
    }

    void removeFromSofa() {
        if (getContext()) {
            getContext()->removeObject(this);
        }

        m_state = NULL;
        m_indice = -1;
    }

private:
    int m_indice;
    std::vector<double> m_force;
    std::vector<double> m_dforce;

    const sofa::type::Vec3d & m_picked_origin;
    const sofa::type::Vec3d & m_picked_dir;
    sofa::core::behavior::BaseMechanicalState * m_state;
};

class PickingVisitor : public sofa::simulation::Visitor {
public:

    PickingVisitor(const sofa::type::Vec3d & o,const sofa::type::Vec3d & d)
    : sofa::simulation::Visitor(sofa::core::ExecParams::defaultInstance())
    , m_picked_origin(o)
    , m_picked_dir(d)
    , m_state(NULL) {
        m_min_dist = std::numeric_limits<double>::max();
    }

    void try_picking(sofa::core::behavior::BaseMechanicalState * mstate) {
        double dotmargin = 0.99995;

        for (unsigned int i=0;i<mstate->getSize();++i) {
            sofa::type::Vec3d p(mstate->getPX(i),mstate->getPY(i),mstate->getPZ(i));
            p -= m_picked_origin;
            double pdist = p.norm();
            double pdot = dot(p,m_picked_dir);
            // we add to the distance to the particle 10 times the distance to the ray to prefer the closest particle of the same surface
            if (pdot / pdist > dotmargin) {
                if (p.norm()<m_min_dist) { // we choose only the closest to the camera
                    m_min_dist = p.norm();
                    m_state = mstate;
                    m_index = i;
                }
            }
        }
    }

    sofa::simulation::Visitor::Result processNodeTopDown(sofa::simulation::Node* node) {
        for_each(this, node, node->mechanicalState, &PickingVisitor::processMstate);
        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::simulation::Visitor::Result processMstate(sofa::simulation::Node */*node*/, sofa::core::behavior::BaseMechanicalState * obj) {
        try_picking(obj);
        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::core::behavior::BaseMechanicalState * getPickedState() {
        return m_state;
    }

    int getPickedIndex() {
        return m_index;
    }

private :
    const sofa::type::Vec3d & m_picked_origin;
    const sofa::type::Vec3d & m_picked_dir;
    sofa::core::behavior::BaseMechanicalState * m_state;
    int m_index;
    double m_min_dist;
};

class SofaSpringInteraction : public gl::BaseInteraction {
public:

    SofaSpringInteraction() {
        m_mouse_forcefield = sofa::core::objectmodel::New<MouseForceField>(m_picked_origin,m_picked_dir);

//        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
//            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
//                root->getValue().getRoot()->addObject(m_mouse_forcefield);
//            }
//        }
    }

    virtual ~SofaSpringInteraction() {
        m_mouse_forcefield->removeFromSofa();
    }

    void add_picking_to_sofa() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
                PickingVisitor v(m_picked_origin,m_picked_dir);
                v.execute(root->getValue().getRoot().get());

                if (v.getPickedState() != NULL) {
                    m_mouse_forcefield->addToSofa(v.getPickedState(),v.getPickedIndex());
                }
            }
        }
    }

    void mouseLeftPressed(int x, int y) override {
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            update_picking_org(x,y);
            add_picking_to_sofa();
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
            m_mouse_forcefield->removeFromSofa();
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
            update_picking_org(x,y);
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



//    void updatePickingForce() {
//        if (m_mouse_forcefield->getContext() == NULL) return;

//        const std::vector<TVec3> & pos = pickingForceField.getContext()->getMstate()->get(VecID::position);
//        if (pickingForceField.d_index.getValue() == -1) return;

//        sofa::type::Vec3d particle = pos[pickingForceField.d_index.getValue()];
//        pickingForceField.d_force.setValue(picked_origin + picked_dir * (particle-picked_origin).dot(picked_dir) - particle);
//    }

//    void stopForcePicking() {
//        if (pickingForceField.getContext() == NULL) return;
//        pickingForceField.d_index.setValue(-1);
//        Node * node = dynamic_cast<Node *>(pickingForceField.getContext());
//        node->detach(&pickingForceField);
//    }


    void update_picking_org(int x, int y) {
        double * viewmatrix = getContext()->getCamera()->getModelViewMatrix();
        double * projmatrix = getContext()->getCamera()->getProjectionMatrix();
        GLint * viewport = getContext()->getCamera()->getViewPort();

        double obj_x = 0, obj_y = 0, obj_z = 0;
        gluUnProject(x, viewport[3]-y, 0, viewmatrix, projmatrix, viewport, &obj_x, &obj_y, &obj_z);

        m_picked_origin = sofa::type::Vec3d(getContext()->getCamera()->getPosition().data());
        m_picked_dir = sofa::type::Vec3d(obj_x, obj_y, obj_z) - m_picked_origin;
        m_picked_dir.normalize();
    }

private:
    sofa::type::Vec3d m_picked_origin;
    sofa::type::Vec3d m_picked_dir;
    MouseForceField::SPtr m_mouse_forcefield;

};

}
