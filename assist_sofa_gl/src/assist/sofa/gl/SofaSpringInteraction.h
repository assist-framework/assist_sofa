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

namespace assist::sofaplugin {

class MouseForceField : public sofa::core::behavior::BaseForceField {
public:
    SOFA_CLASS(MouseForceField,sofa::core::behavior::BaseForceField);

    sofa::core::objectmodel::Data<double> d_stiffness;

    MouseForceField()
    : d_stiffness(initData(&d_stiffness, 100.0, "stiffness", "stiffness of the sptring"))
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

    void addDForce(const sofa::core::MechanicalParams* /*mparams*/, sofa::core::MultiVecDerivId /*dfId*/ ) override {
//        if (m_state == NULL) return;

//        m_dforce[m_indice*m_state->getDerivDimension() + 0] = mparams->kFactor();
//        m_dforce[m_indice*m_state->getDerivDimension() + 1] = mparams->kFactor();
//        m_dforce[m_indice*m_state->getDerivDimension() + 2] = mparams->kFactor();

//        m_state->addFromBuffer(dfId.getId(m_state),m_dforce.data(),m_dforce.size());
    }

    SReal getPotentialEnergy( const sofa::core::MechanicalParams* /*mparams*/) const override { return 0.0; }

    void addKToMatrix(const sofa::core::MechanicalParams* /*mparams*/, const sofa::core::behavior::MultiMatrixAccessor* /*matrix*/) override {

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

//        m_dforce.clear();
//        m_dforce.resize(m_state->getSize() * m_state->getDerivDimension());

        sofa::simulation::Node * ff_ctx = dynamic_cast<sofa::simulation::Node *>(this->getContext());
        sofa::simulation::Node * state_ctx = dynamic_cast<sofa::simulation::Node *>(m_state->getContext());


        if (ff_ctx == NULL) {
            state_ctx->addObject(this);
        } else if (ff_ctx != state_ctx) {
            ff_ctx->removeObject(this);
            state_ctx->addObject(this);
        }
    }

    void removeFromSofa() {
        if (getContext()) {
            getContext()->removeObject(this);
        }

        m_state = NULL;
        m_indice = -1;
    }

    bool hasPickedState() {
        return m_state!=NULL;
    }

    sofa::type::Vec3d m_picked_origin;
    sofa::type::Vec3d m_picked_dir;

private:
    int m_indice;
    std::vector<double> m_force;
//    std::vector<double> m_dforce;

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
//        std::cout << "MOUN DIST = " << m_min_dist << " " << m_picked_origin << " " << m_picked_dir << std::endl;

        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::core::behavior::BaseMechanicalState * getPickedState() {
        return m_state;
    }

    int getPickedIndex() {
        return m_index;
    }

private :
    const sofa::type::Vec3d m_picked_origin;
    const sofa::type::Vec3d m_picked_dir;
    sofa::core::behavior::BaseMechanicalState * m_state;
    int m_index;
    double m_min_dist;
};


class SofaSpringInteraction : public gl::BaseInteraction, public core::BaseNode {
private:
    MouseForceField * m_mouse_forcefield;

public:

//    SofaSpringInteraction()
//    : SofaObject(initSofa()){}

//    MouseForceField * initSofa() {
//        m_mouse_forcefield = new MouseForceField();
//        return m_mouse_forcefield;
//    }

    std::string getClassName() const { return "SofaSpring"; }

    const std::vector<std::shared_ptr<core::BaseParams> > & getInteractionParams() const { return getParams(); }

//    size_t getInteractionId() const { return getId(); }

    void mouseLeftPressed(int x, int y) override {
        auto root = getRoot();
        if(root) {
            update_picking_org(x, y);
            add_picking_to_sofa();
        }
    }

    void mouseRightPressed(int /*x*/, int /*y*/) override {
//        m_mouse_forcefield->removeFromSofa();
    }

    void mouseLeftReleased() override {
        auto root = getRoot();
        if(root) {
            if (hasPickedState()) removeFromSofa();

        }
    }

    void mouseRightReleased() override {
    }

    void mouseMoveEvent(int x, int y) override {
        auto root = getRoot();
        if(root) update_picking_org(x,y);
    }

    void wheelEvent(double ,bool ) override {}


    void update_picking_org(int mouse_x, int mouse_y) {
//        GLint viewport[4];
//        viewport[0] = 0;
//        viewport[1] = 0;
//        viewport[2] = width;
//        viewport[3] = height;

        Mat4x4d viewmatrix;
        Mat4x4d projmatrix;
        GLint viewport[4];


        glGetDoublev(GL_PROJECTION_MATRIX, projmatrix.data());
        glGetDoublev(GL_MODELVIEW_MATRIX, viewmatrix.data());
        glGetIntegerv( GL_VIEWPORT, viewport );

//        std::cout << "==============" << std::endl;
//        std::cout << "POS=" << camera_pos << std::endl;
//        for (unsigned i=0;i<4;i++) {
//            for (unsigned j=0;j<4;j++) {
//                std::cout << viewmatrix[i][j] << " ";
//            }
//            std::cout << std::endl;
//        }

//        std::cout << "VIEW AMT=" << viewmatrix << std::endl;
//        auto imat = viewmatrix.inverted();

//        std::cout << "VIEW = " << viewmatrix << std::endl;
//        std::cout << "PROJ = " << projmatrix << std::endl;
//        std::cout << "VP = " << viewport[2] << " " << viewport[3] << std::endl;

        double obj_x = 0, obj_y = 0, obj_z = 0;
        gluUnProject(0, 0, 0, viewmatrix.data(), projmatrix.data(), viewport, &m_mouse_forcefield->m_picked_origin[0], &m_mouse_forcefield->m_picked_origin[1], &m_mouse_forcefield->m_picked_origin[2]);
        gluUnProject(mouse_x, viewport[3]-mouse_y, 1, viewmatrix.data(), projmatrix.data(), viewport, &obj_x, &obj_y, &obj_z);

//        m_mouse_forcefield->m_picked_origin = sofa::type::Vec3d(imat[3][0],imat[3][1],imat[3][2]);
        m_mouse_forcefield->m_picked_dir = sofa::type::Vec3d(obj_x, obj_y, obj_z) - m_mouse_forcefield->m_picked_origin;
        m_mouse_forcefield->m_picked_dir.normalize();

//        std::cout << "ORG = " << m_mouse_forcefield->m_picked_origin << " dir = " << m_mouse_forcefield->m_picked_dir << std::endl;
    }
private:

    SofaRoot::SPtr getRoot() {
        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            if (SofaRoot::SPtr root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
                return root;
            }
        }
        return NULL;
    }



    void removeFromSofa() {
        m_mouse_forcefield->removeFromSofa();
//        m_mouse_forcefield = NULL;
    }

    void add_picking_to_sofa() {
        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
                PickingVisitor v(m_mouse_forcefield->m_picked_origin,
                                 m_mouse_forcefield->m_picked_dir);
                v.execute(root->getRoot());

                if (v.getPickedState() != NULL) {
                    m_mouse_forcefield->addToSofa(v.getPickedState(),v.getPickedIndex());
                    return;
                }
            }
        }
    }

    bool hasPickedState() {
        return m_mouse_forcefield->hasPickedState();
    }

};

}
