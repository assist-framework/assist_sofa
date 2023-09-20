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

namespace assist::sofaplugin {

class PickingVisitor : public sofa::simulation::Visitor {
public:

    PickingVisitor(sofa::type::Vec3d orig,sofa::type::Vec3d dir,bool can_map)
    : sofa::simulation::Visitor(sofa::core::ExecParams::defaultInstance()) {
        m_state = NULL;
        m_mindist = std::numeric_limits<double>::max();
        m_indice = -1;
        m_picked_origin = orig;
        m_picked_dir = dir;
        m_can_map = can_map;
    }

    void try_picking(sofa::core::behavior::BaseMechanicalState * mstate) {
        double dotmargin = 0.9995;

        std::cout << "try_picking size = " << mstate->getSize() << std::endl;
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
                m_indice = i;
                return;
            }
        }
    }

    sofa::simulation::Visitor::Result processNodeTopDown(sofa::simulation::Node* node) {
        for_each(this, node, node->object, &PickingVisitor::processObject);
        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::simulation::Visitor::Result processObject(sofa::simulation::Node */*node*/, sofa::core::objectmodel::BaseObject* obj) {
        if (sofa::core::behavior::BaseMechanicalState * s = dynamic_cast<sofa::core::behavior::BaseMechanicalState *>(obj)) {
//            if (m_can_map || s->isMechanical())
            {
                std::cout << "FIND " << s->getName() << std::endl;

                try_picking(s);

                if (m_state==NULL) return sofa::simulation::Visitor::RESULT_CONTINUE;
                else return sofa::simulation::Visitor::RESULT_PRUNE;
            }
        }

        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::core::behavior::BaseMechanicalState * getPickedState() {
        return m_state;
    }

    int getIndice() {
        return m_indice;
    }

private :
    sofa::core::behavior::BaseMechanicalState * m_state;
    double m_mindist;
    int m_indice;
    bool m_can_map;
    sofa::type::Vec3d m_picked_origin;
    sofa::type::Vec3d m_picked_dir;
};

class SofaSpringInteraction : public gl::BaseInteraction {
public:

    SofaSpringInteraction()
    {}

    void create_picking_forcefield() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {

                std::cout << "SEARCH STATE" << std::endl;
                PickingVisitor v(picked_origin,picked_dir,true);
                v.execute(root->getValue().getRoot().get());
                if (v.getPickedState() == NULL) return;

                std::cout << "GRAB " << v.getPickedState()->getName() << std::endl;
//                Node * node = dynamic_cast<Node *>(v.getPickedState()->getContext());
//                node->attach(&pickingForceField);
//                pickingForceField.d_index.setValue(v.getIndice());
//                pickingForceField.d_force.setValue(TVec3());

                return;
            }
        }
    }

    void mouseLeftPressed(int x, int y) override {
        update_picking_org(x,y);
        create_picking_forcefield();

    }

    void mouseRightPressed(int /*x*/, int /*y*/) override {}

    void mouseLeftReleased() override {}

    void mouseRightReleased() override {}

    void mouseMoveEvent(int x, int y) override {
        update_picking_org(x,y);
        updatePickingForce();
    }

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    void update_picking_org(int x, int y) {
        if (getContext()->getCamera() == NULL) return;

        double viewmatrix[16];
        glGetDoublev(GL_MODELVIEW_MATRIX,viewmatrix);
        double projmatrix[16];
        glGetDoublev(GL_PROJECTION_MATRIX,projmatrix);
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT,viewport);
        double obj_x = 0, obj_y = 0, obj_z = 0;
        gluUnProject(x, viewport[3]-y, 0, viewmatrix, projmatrix, viewport, &obj_x, &obj_y, &obj_z);

        picked_origin = sofa::type::Vec3d(getContext()->getCamera()->getPosition().data());

//        std::cout << " x " << x << " " << y << " " << viewport[2] << " " << viewport[3] << std::endl;
//        std::cout << picked_origin << std::endl;
        picked_dir = sofa::type::Vec3d(obj_x, obj_y, obj_z) - picked_origin;

//        std::cout << picked_dir << std::endl;
        picked_dir.normalize();
    }

    void updatePickingForce() {
//        if (pickingForceField.getContext() == NULL) return;

//        const std::vector<TVec3> & pos = pickingForceField.getContext()->getMstate()->get(VecID::position);
//        if (pickingForceField.d_index.getValue() == -1) return;

//        TVec3 particle = pos[pickingForceField.d_index.getValue()];
//        pickingForceField.d_force.setValue(picked_origin + picked_dir * (particle-picked_origin).dot(picked_dir) - particle);
    }

//    void stopForcePicking() {
//        if (pickingForceField.getContext() == NULL) return;
//        pickingForceField.d_index.setValue(-1);
//        Node * node = dynamic_cast<Node *>(pickingForceField.getContext());
//        node->detach(&pickingForceField);
//    }

private:
    bool m_start_click;
    sofa::type::Vec3d picked_origin;
    sofa::type::Vec3d picked_dir;
};

}
