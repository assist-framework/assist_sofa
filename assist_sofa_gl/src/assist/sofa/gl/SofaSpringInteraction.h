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

namespace assist::sofaplugin {


class MouseForceField : public sofa::core::behavior::BaseForceField {
public:
    SOFA_CLASS(MouseForceField,sofa::core::behavior::BaseForceField);

    MouseForceField(const sofa::type::Vec3d & o,const sofa::type::Vec3d & d)
    : m_picked_origin(o)
    , m_picked_dir(d)
    , m_state(NULL) {
        setName("MouseForceField");
    }

    void addForce(const sofa::core::MechanicalParams* /*mparams*/, sofa::core::MultiVecDerivId fId ) override {
        std::cout << "ADD FORCE : " << m_force.size() << std::endl;
//        m_state->addFromBuffer(fId.getId(m_state),m_force.data(),m_force.size());
    }

    void addDForce(const sofa::core::MechanicalParams* mparams, sofa::core::MultiVecDerivId dfId ) override {

    }

    SReal getPotentialEnergy( const sofa::core::MechanicalParams* /*mparams*/) const override { return 0.0; }

    void addKToMatrix(const sofa::core::MechanicalParams* mparams, const sofa::core::behavior::MultiMatrixAccessor* matrix ) override {

    }

//    void activate(sofa::core::behavior::BaseMechanicalState * m, int i) {
//        std::cout << "ACTIVATE" << std::endl;
//        m_state = m;
//        m_indice = i;
//        m_state->getContext()->addObject(this);

//        m_force.clear();
//        m_force.resize(m_state->getSize() * m_state->getDerivDimension());

//        for (unsigned i=0;i<m_state->getSize();i+=m_state->getDerivDimension()) {
//            m_force[i + 1] = 10.0;
//        }
//    }

//    void deactivate() {
//        if (getContext()) getContext()->removeObject(this);
//        m_state = NULL;
//        m_indice = -1;
//    }

    void draw(const sofa::core::visual::VisualParams * vparams) {
//        std::cout << "DRAW" << std::endl;

//                std::cout << "TEST = " << m_test << std::endl;
        if (m_state) {
            sofa::type::Vec3d p(m_state->getPX(m_indice),m_state->getPY(m_indice),m_state->getPZ(m_indice));
            vparams->drawTool()->drawSphere(p, 0.5);
        }

//        vparams->drawTool()->drawSphere(m_picked_dir, 0.5);
//        vparams->drawTool()->drawSphere(m_picked_dir + m_picked_origin * 2, 0.5);
    }



    void addToSofa(sofa::core::behavior::BaseMechanicalState * s, int i) {
        if (s == NULL) return;

        m_indice = i;

        if (m_state == s) return; // nothing to do

        if (getContext() != NULL && getContext() != s->getContext())
            getContext()->removeObject(this);

        m_state = s;

        if (getContext() != m_state->getContext())
            m_state->getContext()->addObject(this);
    }

    void removeFromSofa() {
        if (getContext()) {
            std::cout << "REMOVE OBJECT" << std::endl;
            getContext()->removeObject(this);
        }

        m_state = NULL;
        m_indice = -1;
    }

private:
    int m_indice;
    std::vector<double> m_force;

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
    , m_state(NULL)
    , m_index(-1) {
        m_mindist = std::numeric_limits<double>::max();
    }

    void try_picking(sofa::core::behavior::BaseMechanicalState * mstate) {
        double dotmargin = 0.9995;

        for (unsigned int i=0;i<mstate->getSize();++i) {
            sofa::type::Vec3d p(mstate->getPX(i),mstate->getPY(i),mstate->getPZ(i));
            p -= m_picked_origin;
            double pdist = p.norm();
            double pdot = dot(p,m_picked_dir);
            // we add to the distance to the particle 10 times the distance to the ray to prefer the closest particle of the same surface
            double dist = pdist + 10 * (m_picked_dir * pdot - p).norm();
            if (pdot / pdist > dotmargin && dist < m_mindist) {
                m_mindist = dist;
                m_state = mstate;
                m_index = i;
            }
        }
    }

    sofa::simulation::Visitor::Result processNodeTopDown(sofa::simulation::Node* node) {
        for_each(this, node, node->mechanicalState, &PickingVisitor::processMstate);
        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::simulation::Visitor::Result processMstate(sofa::simulation::Node */*node*/, sofa::core::behavior::BaseMechanicalState * obj) {
        try_picking(obj);

//        if ()
//            return sofa::simulation::Visitor::RESULT_PRUNE;
//        else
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
    double m_mindist;
};

class SofaSpringInteraction : public gl::BaseInteraction {
public:

    SofaSpringInteraction() {
        m_mouse_forcefield = sofa::core::objectmodel::New<MouseForceField>(m_picked_origin,m_picked_dir);

        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
                root->getValue().getRoot()->addObject(m_mouse_forcefield);
            }
        }
    }

    virtual ~SofaSpringInteraction() {
        m_mouse_forcefield->removeFromSofa();
    }

    void add_picking_to_sofa() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
                PickingVisitor v(m_picked_origin,m_picked_dir);
                v.execute(root->getValue().getRoot().get());

                if (v.getPickedState()) {
                    m_mouse_forcefield->addToSofa(v.getPickedState(),
                                                  v.getPickedIndex());
                }
            }
        }
    }

    void mouseLeftPressed(int x, int y) override {
        std::cout << "CLICK " << x << " " << y << std::endl;
        update_picking_org(x,y);
        add_picking_to_sofa();
    }

    void mouseRightPressed(int /*x*/, int /*y*/) override {}

    void mouseLeftReleased() override {
//        m_mouse_forcefield->removeFromSofa();
    }

    void mouseRightReleased() override {}

    void mouseMoveEvent(int x, int y) override {
        update_picking_org(x,y);
    }

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}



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
        double viewmatrix[16];
        glGetDoublev(GL_MODELVIEW_MATRIX,viewmatrix);
        double projmatrix[16];
        glGetDoublev(GL_PROJECTION_MATRIX,projmatrix);
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT,viewport);
        double obj_x = 0, obj_y = 0, obj_z = 0;
        gluUnProject(x, viewport[3]-y, 0, viewmatrix, projmatrix, viewport, &obj_x, &obj_y, &obj_z);

        m_picked_origin = sofa::type::Vec3d(getContext()->getCamera()->getPosition().data());

//        std::cout << " x " << x << " " << y << " " << viewport[2] << " " << viewport[3] << std::endl;
//        std::cout << picked_origin << std::endl;
        m_picked_dir = sofa::type::Vec3d(obj_x, obj_y, obj_z) - m_picked_origin;

//        std::cout << picked_dir << std::endl;
        m_picked_dir.normalize();
    }

private:
    sofa::type::Vec3d m_picked_origin;
    sofa::type::Vec3d m_picked_dir;
    MouseForceField::SPtr m_mouse_forcefield;

};

}
