#pragma once

#include <assist/gl/interaction/BaseInteraction.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/type/Vec.h>
#include <sofa/simulation/Visitor.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/ExecParams.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>
#include <GL/glew.h>
#include <GL/gl.h>
#include <assist/gl/GLContext.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <sofa/core/behavior/BaseForceField.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/core/MechanicalParams.h>
#include <assist/core/model/InternalData.h>
#include <cmath>
#include <limits>
#include <sstream>

namespace assist::sofaplugin {

class MouseForceField : public sofa::core::behavior::BaseForceField {
public:
    SOFA_CLASS(MouseForceField,sofa::core::behavior::BaseForceField);

    enum class MarkerStyle { Spring, FixedPoint };

    MouseForceField()
    : sofa::core::behavior::BaseForceField()
    , m_indice(-1)
    , m_stiffness(1.0)
    , m_marker_radius(0.5)
    , m_marker_scale(0.01)
    , m_marker_style(MarkerStyle::Spring)
    , m_marker_visible(true)
    , m_state(NULL) {
        setName("MouseForceField");
    }

    void addForce(const sofa::core::MechanicalParams* /*mparams*/, sofa::core::MultiVecDerivId fId,
                  sofa::core::ConstMultiVecCoordId /*xId*/,
                  sofa::core::ConstMultiVecDerivId /*vId*/) override {
        if (m_state == NULL) return;

        sofa::type::Vec3d particle(m_state->getPX(m_indice),m_state->getPY(m_indice),m_state->getPZ(m_indice));

        const sofa::type::Vec3d force = m_target - particle;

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
        if (!m_marker_visible || !vparams->drawTool()) return;

        if (m_state) {
            sofa::type::Vec3d p(m_state->getPX(m_indice),m_state->getPY(m_indice),m_state->getPZ(m_indice));
            if (m_marker_style == MarkerStyle::FixedPoint) {
                // A fixed point is a quiet three-axis cross, not the large
                // orange mouse-spring sphere. Its extent is one percent of
                // the selected object's diagonal.
                const auto color = sofa::type::RGBAColor(0.32f, 0.72f, 0.92f, 0.90f);
                for (unsigned axis = 0; axis < 3; ++axis) {
                    sofa::type::Vec3d delta(0.0, 0.0, 0.0);
                    delta[axis] = m_marker_radius;
                    vparams->drawTool()->drawLine(m_target - delta,
                                                  m_target + delta, color);
                }
            } else {
                const auto color = sofa::type::RGBAColor(1.0f, 0.55f, 0.08f, 1.0f);
                vparams->drawTool()->drawLine(p, m_target, color);
                vparams->drawTool()->drawSphere(m_target, m_marker_radius, color);
            }
        }
    }

    void addToSofa(sofa::core::behavior::BaseMechanicalState * s, int i) {
        if (s == NULL) return;

        m_indice = i;

        if (m_state == s) return; // nothing to do

        m_state = s;
        m_force.clear();
        m_force.resize(m_state->getSize() * m_state->getDerivDimension());
        m_target = sofa::type::Vec3d(
            m_state->getPX(m_indice), m_state->getPY(m_indice),
            m_state->getPZ(m_indice));
        updateMarkerRadius();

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

    void setMarkerScale(double scale) {
        if (std::isfinite(scale) && scale > 0.0) {
            m_marker_scale = scale;
            updateMarkerRadius();
        }
    }

    void setMarkerStyle(MarkerStyle style) { m_marker_style = style; }

    void setMarkerVisible(bool visible) { m_marker_visible = visible; }

    void updateTargetFromRay() {
        if (!m_state) return;
        const sofa::type::Vec3d particle(
            m_state->getPX(m_indice), m_state->getPY(m_indice),
            m_state->getPZ(m_indice));
        m_target = m_picked_origin
            + m_picked_dir * dot(particle - m_picked_origin, m_picked_dir);
    }

    std::string description() const {
        if (!m_state) return {};
        std::ostringstream out;
        out << m_state->getPathName() << '[' << m_indice << ']';
        return out.str();
    }

    sofa::core::behavior::BaseMechanicalState* state() const { return m_state; }
    int index() const { return m_indice; }
    double markerRadius() const { return m_marker_radius; }

    void updateMarkerRadius() {
        if (!m_state || m_state->getSize() == 0) return;
        sofa::type::Vec3d minimum(
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::max());
        sofa::type::Vec3d maximum(
            std::numeric_limits<double>::lowest(),
            std::numeric_limits<double>::lowest(),
            std::numeric_limits<double>::lowest());
        for (sofa::Size i = 0; i < m_state->getSize(); ++i) {
            const sofa::type::Vec3d p(
                m_state->getPX(i), m_state->getPY(i), m_state->getPZ(i));
            for (unsigned axis = 0; axis < 3; ++axis) {
                minimum[axis] = std::min(minimum[axis], p[axis]);
                maximum[axis] = std::max(maximum[axis], p[axis]);
            }
        }
        const double diagonal = (maximum - minimum).norm();
        if (std::isfinite(diagonal) && diagonal > 1e-12)
            m_marker_radius = static_cast<float>(diagonal * m_marker_scale);
    }

private:
    int m_indice;
    std::vector<double> m_force;
    double m_stiffness;
    float m_marker_radius;
    double m_marker_scale;
    MarkerStyle m_marker_style;
    bool m_marker_visible;
    sofa::type::Vec3d m_target;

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
            if (pdist > 1e-12 && pdot / pdist > dotmargin) {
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
    : d_stiffness(_init(1.0,"stiffness","Spring stiffness used to deform the selected SOFA point"))
    , m_mouse_forcefield(NULL) {}

    ~SofaSpringInteraction() { clearAttachments(); }

    std::string getClassName() const override { return "SofaSpring"; }

    Iterable<core::BaseParams> getInteractionParams() const override { return getParams(); }

    size_t getInteractionId() const override { return (long) this; }

    void mouseLeftPressed(int x, int y) override {
        if (m_mouse_forcefield && m_mouse_forcefield->hasPickedState())
            m_mouse_forcefield->removeFromSofa();
        m_mouse_forcefield = nullptr;

        getForceField()->setStiffness(d_stiffness.getValue());
        getForceField()->setMarkerScale(markerScale());

        auto root = getRoot();
        if(root) {
            update_picking_org(x, y);
            add_picking_to_sofa();
        }
    }

    void mouseRightPressed(int /*x*/, int /*y*/) override {
        removeActiveAttachment();
    }

    void mouseLeftReleased() override {
        auto root = getRoot();
        if(root) {
            if (hasPickedState()) {
                if (keepAttachmentOnRelease()) {
                    m_attachments.push_back(m_mouse_forcefield);
                    m_mouse_forcefield = nullptr;
                    attachmentsChanged();
                } else {
                    removeFromSofa();
                }
            }

        }
    }

    void mouseRightReleased() override {
    }

    void mouseMoveEvent(int x, int y) override {
        auto root = getRoot();
        if(root) {
            update_picking_org(x,y);
            if (m_mouse_forcefield)
                m_mouse_forcefield->updateTargetFromRay();
        }
    }

    void wheelEvent(double ,bool ) override {}

    void draw() override {
        processAttachmentActions();
        const double scale = markerScale();
        if (m_mouse_forcefield) {
            m_mouse_forcefield->setStiffness(d_stiffness.getValue());
            m_mouse_forcefield->setMarkerScale(scale);
        }
        for (const auto& attachment : m_attachments) {
            attachment->setStiffness(d_stiffness.getValue());
            attachment->setMarkerScale(scale);
        }
    }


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

protected:
    virtual bool keepAttachmentOnRelease() const { return false; }
    virtual void processAttachmentActions() {}
    virtual void attachmentsChanged() {}

    double markerScale() const {
        return 0.01;
    }

    void clearAttachments() {
        if (m_mouse_forcefield && m_mouse_forcefield->hasPickedState())
            m_mouse_forcefield->removeFromSofa();
        m_mouse_forcefield = nullptr;
        for (const auto& attachment : m_attachments)
            if (attachment) attachment->removeFromSofa();
        m_attachments.clear();
        attachmentsChanged();
    }

    void removeAttachment(std::size_t index) {
        if (index >= m_attachments.size()) return;
        if (m_attachments[index]) m_attachments[index]->removeFromSofa();
        m_attachments.erase(m_attachments.begin() + index);
        attachmentsChanged();
    }

    void removeActiveAttachment() {
        if (m_mouse_forcefield && m_mouse_forcefield->hasPickedState())
            m_mouse_forcefield->removeFromSofa();
        m_mouse_forcefield = nullptr;
    }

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

protected:
    MouseForceField::SPtr m_mouse_forcefield;
    std::vector<MouseForceField::SPtr> m_attachments;
};

// Persistent springs are deliberately a separate tool.  SofaSpring above
// retains the historical press-drag-release behaviour and never leaves scene
// components behind.
class SofaSpringAttachmentInteraction final : public SofaSpringInteraction {
public:
    std::string getClassName() const override { return "SofaSpringAttachment"; }

    bool hasPersistentState() const override { return !m_attachments.empty(); }

    std::vector<std::string> getPersistentItems() const override {
        std::vector<std::string> items;
        items.reserve(m_attachments.size());
        for (const auto& attachment : m_attachments)
            items.push_back(attachment ? attachment->description() : std::string{});
        return items;
    }

    void removePersistentItem(std::size_t index) override {
        removeAttachment(index);
    }

    void setPersistentVisualsVisible(bool visible) override {
        for (const auto& attachment : m_attachments)
            if (attachment) attachment->setMarkerVisible(visible);
    }

protected:
    bool keepAttachmentOnRelease() const override { return true; }
};

// A fixed point is created only after the drag finishes: the ordinary spring
// remains the interactive handle while the mouse is down, then a native SOFA
// FixedProjectiveConstraint freezes the released point.  Each constraint keeps
// the selected MechanicalState template, so Vec3/CudaVec3 scenes use their
// corresponding SOFA implementation.
class SofaFixedPointInteraction final : public SofaSpringInteraction {
public:
    SofaFixedPointInteraction()
    {
        // This stiffness is used only by the temporary mouse spring while the
        // point is being positioned.  The released point is projective/exact.
        d_stiffness.setValue(1.0);
    }

    ~SofaFixedPointInteraction() { clearFixedPoints(); }

    std::string getClassName() const override { return "SofaFixedPoint"; }

    // Stiffness only belongs to springs. The temporary drag spring is an
    // internal implementation detail and must not leak into FixedPoint's UI.
    Iterable<core::BaseParams> getInteractionParams() const override {
        return core::makeEmptyIterable<core::BaseParams>();
    }

    bool hasPersistentState() const override { return !m_fixed_points.empty(); }

    std::vector<std::string> getPersistentItems() const override {
        std::vector<std::string> items;
        items.reserve(m_fixed_points.size());
        for (const auto& fixed : m_fixed_points) items.push_back(fixed.label);
        return items;
    }

    void removePersistentItem(std::size_t index) override {
        removeFixedPoint(index);
    }

    void setPersistentVisualsVisible(bool visible) override {
        for (const auto& fixed : m_fixed_points)
            if (fixed.marker) fixed.marker->setMarkerVisible(visible);
    }

    void mouseLeftReleased() override {
        if (!m_mouse_forcefield || !m_mouse_forcefield->hasPickedState()) return;
        auto* state = m_mouse_forcefield->state();
        const int index = m_mouse_forcefield->index();
        const std::string label = m_mouse_forcefield->description();
        m_mouse_forcefield->removeFromSofa();
        m_mouse_forcefield = nullptr;

        auto* node = state
            ? dynamic_cast<sofa::simulation::Node*>(state->getContext()) : nullptr;
        if (!node || index < 0) return;

        sofa::core::objectmodel::BaseObjectDescription description(
            "AssistFixedPoint", "FixedProjectiveConstraint");
        description.setAttribute("template", state->getTemplateName());
        description.setAttribute("indices", std::to_string(index));
        description.setAttribute("showObject", "false");
        description.setAttribute("activate_projectVelocity", "true");
        auto constraint = sofa::core::ObjectFactory::getInstance()->createObject(
            node, &description);
        if (!constraint) return;
        constraint->init();

        auto marker = sofa::core::objectmodel::New<MouseForceField>();
        marker->setStiffness(0.0);
        marker->setMarkerScale(markerScale());
        marker->setMarkerStyle(MouseForceField::MarkerStyle::FixedPoint);
        marker->addToSofa(state, index);
        m_fixed_points.push_back({constraint, marker, label});
    }

    void draw() override {
        SofaSpringInteraction::draw();
        for (auto& fixed : m_fixed_points) {
            fixed.marker->setStiffness(0.0);
            fixed.marker->setMarkerScale(markerScale());
            fixed.marker->setMarkerStyle(MouseForceField::MarkerStyle::FixedPoint);
        }
    }

private:
    struct FixedPoint {
        sofa::core::objectmodel::BaseObject::SPtr constraint;
        MouseForceField::SPtr marker;
        std::string label;
    };

    void removeFixedPoint(std::size_t index) {
        if (index >= m_fixed_points.size()) return;
        auto& fixed = m_fixed_points[index];
        if (fixed.marker) fixed.marker->removeFromSofa();
        if (fixed.constraint && fixed.constraint->getContext())
            fixed.constraint->getContext()->removeObject(fixed.constraint.get());
        m_fixed_points.erase(m_fixed_points.begin() + index);
    }

    void clearFixedPoints() {
        while (!m_fixed_points.empty())
            removeFixedPoint(m_fixed_points.size() - 1);
    }

    std::vector<FixedPoint> m_fixed_points;
};

}
