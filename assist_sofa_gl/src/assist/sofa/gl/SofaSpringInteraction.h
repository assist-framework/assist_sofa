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
#include <sofa/core/MechanicalParams.h>
#include <assist/core/model/InternalData.h>

namespace assist::sofaplugin {

class MouseForceField : public sofa::core::behavior::BaseForceField {
public:
    SOFA_CLASS(MouseForceField,sofa::core::behavior::BaseForceField);

    MouseForceField()
    : sofa::core::behavior::BaseForceField()
    , m_state(NULL) {
        setName("MouseForceField");
    }

    void addForce(const sofa::core::MechanicalParams* /*mparams*/, sofa::core::MultiVecDerivId fId,
                  sofa::core::ConstMultiVecCoordId /*xId*/,
                  sofa::core::ConstMultiVecDerivId /*vId*/) override {
        if (m_state == NULL) return;

        sofa::type::Vec3d particle(m_state->getPX(m_indice),m_state->getPY(m_indice),m_state->getPZ(m_indice));

        sofa::type::Vec3d force = m_picked_origin + m_picked_dir * dot(particle-m_picked_origin,m_picked_dir) - particle;

        m_force[m_indice*m_state->getDerivDimension() + 0] = force[0] * m_stiffness;
        m_force[m_indice*m_state->getDerivDimension() + 1] = force[1] * m_stiffness;
        m_force[m_indice*m_state->getDerivDimension() + 2] = force[2] * m_stiffness;

        m_state->addFromBuffer(fId.getId(m_state),m_force.data(),m_force.size());
    }

    void addDForce(const sofa::core::MechanicalParams* /*mparams*/, sofa::core::MultiVecDerivId /*dfId*/,
                   sofa::core::ConstMultiVecDerivId /*dxId*/, sofa::core::ConstMultiVecCoordId /*xId*/,
                   sofa::core::ConstMultiVecDerivId /*vId*/) override {
//        if (m_state == NULL) return;

//        m_dforce[m_indice*m_state->getDerivDimension() + 0] = mparams->kFactor();
//        m_dforce[m_indice*m_state->getDerivDimension() + 1] = mparams->kFactor();
//        m_dforce[m_indice*m_state->getDerivDimension() + 2] = mparams->kFactor();

//        m_state->addFromBuffer(dfId.getId(m_state),m_dforce.data(),m_dforce.size());
    }

    SReal getPotentialEnergy(const sofa::core::MechanicalParams* /*mparams*/,sofa::core::ConstMultiVecCoordId /*xId*/) const override {
        return 0.0;
    }

    void addKToMatrix(const sofa::core::MechanicalParams* /*mparams*/, const sofa::core::behavior::MultiMatrixAccessor* /*matrix*/) override {

    }

    void draw(const sofa::core::visual::VisualParams * vparams) override {
        if (! vparams->drawTool()) return;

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

    void setStiffness(double d) {
        m_stiffness = d;
    }

private:
    int m_indice;
    std::vector<double> m_force;
    double m_stiffness;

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

    sofa::simulation::Visitor::Result processNodeTopDown(sofa::simulation::Node* node) override {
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


class SofaSpringInteraction : public gl::BaseInteraction, public core::ParamsContainer {
public:

    Params<double> d_stiffness;

    SofaSpringInteraction()
    : d_stiffness(_init(1.0,"stiffness","Striffness of the strping"))
    , m_mouse_forcefield(NULL) {}

    std::string getClassName() const override { return "SofaSpring"; }

    Iterable<core::BaseParams> getInteractionParams() const override { return getParams(); }

    size_t getInteractionId() const override { return (long) this; }

    void mouseLeftPressed(int x, int y) override {
        getForceField()->setStiffness(d_stiffness.getValue());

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

        double obj_x = 0, obj_y = 0, obj_z = 0;
        gluUnProject(0, 0, 0, viewmatrix.data(), projmatrix.data(), viewport,
                    &getForceField()->m_picked_origin[0],
                    &getForceField()->m_picked_origin[1],
                    &getForceField()->m_picked_origin[2]);
        gluUnProject(mouse_x, viewport[3]-mouse_y, 1, viewmatrix.data(), projmatrix.data(), viewport, &obj_x, &obj_y, &obj_z);

        getForceField()->m_picked_dir = sofa::type::Vec3d(obj_x, obj_y, obj_z) - getForceField()->m_picked_origin;
        getForceField()->m_picked_dir.normalize();
    }

private:
    SofaRoot * getRoot() {
        for (auto n : core::RootContext::getRootContext()->getNodes()) {
            if (SofaRoot * root = dynamic_cast<SofaRoot*>(n)) {
                return root;
            }
        }
        return NULL;
    }

    void removeFromSofa() {
        getForceField()->removeFromSofa();
        m_mouse_forcefield = NULL;
    }

    void add_picking_to_sofa() {
        for (auto n : core::RootContext::getRootContext()->getNodes()) {
            if (SofaRoot * root = dynamic_cast<SofaRoot*>(n)) {
                PickingVisitor v(getForceField()->m_picked_origin,
                                 getForceField()->m_picked_dir);
                v.execute(root->getSofaObject());

                if (v.getPickedState() != NULL) {
                    getForceField()->addToSofa(v.getPickedState(),v.getPickedIndex());
                    return;
                }
            }
        }
    }

    bool hasPickedState() {
        return getForceField()->hasPickedState();
    }

    MouseForceField::SPtr getForceField() {
        if (m_mouse_forcefield == NULL) {
            m_mouse_forcefield = sofa::core::objectmodel::New<MouseForceField>();
        }
        return m_mouse_forcefield;
    }

private:
    MouseForceField::SPtr m_mouse_forcefield;
};

}
