#include <assist/shared_memory/SharedMemoryFactory.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>

#include <sofa/core/behavior/BaseForceField.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/core/MechanicalParams.h>
#include <sofa/core/ExecParams.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/simulation/Visitor.h>
#include <sofa/simulation/Node.h>
#include <sofa/type/Vec.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace assist::shared_memory {
namespace {

using assist::sofaplugin::SofaRoot;

static std::vector<SofaRoot*> current_roots()
{
    std::vector<SofaRoot*> roots;
    auto* root_context = core::RootContext::getRootContext();
    if (!root_context) return roots;
    auto access = root_context->getFastAccess<SofaRoot>();
    for (auto it = access->cbegin(); it != access->cend(); ++it) {
        if (*it) roots.push_back(*it);
    }
    return roots;
}

static bool root_is_alive(SofaRoot* candidate)
{
    const auto roots = current_roots();
    return std::find(roots.begin(), roots.end(), candidate) != roots.end();
}

class BlenderMouseForceField : public sofa::core::behavior::BaseForceField {
public:
    SOFA_CLASS(BlenderMouseForceField, sofa::core::behavior::BaseForceField);

    BlenderMouseForceField()
        : sofa::core::behavior::BaseForceField()
        , m_index(-1)
        , m_stiffness(1.0)
        , m_state(nullptr)
    {
        setName("BlenderMouseForceField");
    }

    void addForce(const sofa::core::MechanicalParams*, sofa::core::MultiVecDerivId fId) override
    {
        if (!m_state || m_index < 0 || static_cast<unsigned>(m_index) >= m_state->getSize()) return;
        sofa::type::Vec3d particle(m_state->getPX(m_index), m_state->getPY(m_index), m_state->getPZ(m_index));
        const sofa::type::Vec3d target = ray_origin + ray_direction * dot(particle - ray_origin, ray_direction);
        const sofa::type::Vec3d force = target - particle;

        if (m_force.size() != m_state->getSize() * m_state->getDerivDimension())
            m_force.assign(m_state->getSize() * m_state->getDerivDimension(), 0.0);
        else
            std::fill(m_force.begin(), m_force.end(), 0.0);

        const unsigned dim = m_state->getDerivDimension();
        if (dim > 0) m_force[m_index * dim + 0] = force[0] * m_stiffness;
        if (dim > 1) m_force[m_index * dim + 1] = force[1] * m_stiffness;
        if (dim > 2) m_force[m_index * dim + 2] = force[2] * m_stiffness;
        m_state->addFromBuffer(fId.getId(m_state), m_force.data(), m_force.size());
    }

    // The interactive spring works with explicit solvers without a tangent.
    // An implicit/Newton solve should eventually add the corresponding spring
    // Jacobian here (and in addKToMatrix), but leaving it empty matches the
    // existing Assist SofaSpringInteraction behaviour.
    void addDForce(const sofa::core::MechanicalParams*, sofa::core::MultiVecDerivId) override {}
    SReal getPotentialEnergy(const sofa::core::MechanicalParams*) const override { return 0.0; }
    void addKToMatrix(const sofa::core::MechanicalParams*, const sofa::core::behavior::MultiMatrixAccessor*) override {}

    void draw(const sofa::core::visual::VisualParams* vparams) override
    {
        if (!vparams->drawTool() || !m_state || m_index < 0) return;
        sofa::type::Vec3d p(m_state->getPX(m_index), m_state->getPY(m_index), m_state->getPZ(m_index));
        vparams->drawTool()->drawSphere(p, 0.5);
    }

    void attach(sofa::core::behavior::BaseMechanicalState* state, int index)
    {
        if (!state || index < 0) return;
        m_index = index;
        m_state = state;
        m_force.assign(m_state->getSize() * m_state->getDerivDimension(), 0.0);

        auto* ff_ctx = dynamic_cast<sofa::simulation::Node*>(getContext());
        auto* state_ctx = dynamic_cast<sofa::simulation::Node*>(m_state->getContext());
        if (!state_ctx) { m_state = nullptr; m_index = -1; return; }
        if (!ff_ctx) state_ctx->addObject(this);
        else if (ff_ctx != state_ctx) {
            ff_ctx->removeObject(this);
            state_ctx->addObject(this);
        }
    }

    void detach()
    {
        if (getContext()) getContext()->removeObject(this);
        m_state = nullptr;
        m_index = -1;
        m_force.clear();
    }

    bool attached() const { return m_state != nullptr; }
    void setStiffness(double value) { m_stiffness = value; }

    sofa::type::Vec3d ray_origin;
    sofa::type::Vec3d ray_direction{0.0, 0.0, -1.0};

private:
    int m_index;
    std::vector<double> m_force;
    double m_stiffness;
    sofa::core::behavior::BaseMechanicalState* m_state;
};

class BlenderPickingVisitor : public sofa::simulation::Visitor {
public:
    BlenderPickingVisitor(const sofa::type::Vec3d& origin, const sofa::type::Vec3d& direction)
        : sofa::simulation::Visitor(sofa::core::ExecParams::defaultInstance())
        , m_origin(origin)
        , m_direction(direction)
    {}

    sofa::simulation::Visitor::Result processNodeTopDown(sofa::simulation::Node* node) override
    {
        for_each(this, node, node->mechanicalState, &BlenderPickingVisitor::processMstate);
        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::simulation::Visitor::Result processMstate(sofa::simulation::Node*, sofa::core::behavior::BaseMechanicalState* state)
    {
        if (!state) return sofa::simulation::Visitor::RESULT_CONTINUE;
        // Keep the same angular picking semantics as the existing OpenGL
        // SofaSpringInteraction, but avoid the zero-distance division.
        constexpr double dot_margin = 0.99995;
        for (unsigned int i = 0; i < state->getSize(); ++i) {
            sofa::type::Vec3d p(state->getPX(i), state->getPY(i), state->getPZ(i));
            p -= m_origin;
            const double distance = p.norm();
            if (distance <= 1e-12) continue;
            const double projection = dot(p, m_direction);
            if (projection <= 0.0 || projection / distance <= dot_margin) continue;
            if (distance < m_min_distance) {
                m_min_distance = distance;
                m_state = state;
                m_index = static_cast<int>(i);
            }
        }
        return sofa::simulation::Visitor::RESULT_CONTINUE;
    }

    sofa::core::behavior::BaseMechanicalState* state() const { return m_state; }
    int index() const { return m_index; }

private:
    sofa::type::Vec3d m_origin;
    sofa::type::Vec3d m_direction;
    sofa::core::behavior::BaseMechanicalState* m_state = nullptr;
    int m_index = -1;
    double m_min_distance = std::numeric_limits<double>::max();
};

class SofaRemoteSpringController {
public:
    explicit SofaRemoteSpringController(SofaRoot* root) : m_root(root) {}
    ~SofaRemoteSpringController() { deactivate(); }

    void handle(const RemotePointerEvent& event)
    {
        if (!root_is_alive(m_root)) { deactivate(); return; }
        sofa::type::Vec3d origin(event.ray_origin[0], event.ray_origin[1], event.ray_origin[2]);
        sofa::type::Vec3d direction(event.ray_direction[0], event.ray_direction[1], event.ray_direction[2]);
        if (direction.norm() <= 1e-12) return;
        direction.normalize();

        if (event.type == RemotePointerEventType::Press) {
            deactivate();
            BlenderMouseForceField::SPtr force(new BlenderMouseForceField());
            force->ray_origin = origin;
            force->ray_direction = direction;
            force->setStiffness(1.0);

            BlenderPickingVisitor visitor(origin, direction);
            visitor.execute(m_root->getSofaObject());
            if (visitor.state()) {
                force->attach(visitor.state(), visitor.index());
                m_force = force;
            }
        } else if (event.type == RemotePointerEventType::Move) {
            if (m_force) {
                m_force->ray_origin = origin;
                m_force->ray_direction = direction;
            }
        } else if (event.type == RemotePointerEventType::Release ||
                   event.type == RemotePointerEventType::Cancel) {
            deactivate();
        }
    }

    void deactivate()
    {
        if (m_force) m_force->detach();
        m_force = nullptr;
    }

private:
    SofaRoot* m_root = nullptr;
    BlenderMouseForceField::SPtr m_force;
};

static std::vector<RemoteActionRegistration> sofa_actions()
{
    std::vector<RemoteActionRegistration> out;
    const auto roots = current_roots();
    for (size_t index = 0; index < roots.size(); ++index) {
        SofaRoot* root = roots[index];
        if (!root) continue;
        std::string root_name = root->getName() ? root->getName() : "";
        if (root_name.empty()) root_name = "SofaRoot " + std::to_string(index + 1);
        const std::string group = "SOFA / " + root_name;
        const std::string prefix = "sofa/" + std::to_string(index);
        const bool animated = root->d_accessor.getValue().isAnimated();

        RemoteActionRegistration animate;
        animate.description.id = prefix + "/animate";
        animate.description.label = "Animate";
        animate.description.group = group;
        animate.description.description = "Start SOFA animation";
        animate.description.enabled = !animated;
        animate.invoke = [root](int) {
            if (root_is_alive(root)) root->d_accessor.getValue().animate(0);
        };
        out.push_back(std::move(animate));

        RemoteActionRegistration stop;
        stop.description.id = prefix + "/stop";
        stop.description.label = "Stop";
        stop.description.group = group;
        stop.description.description = "Stop SOFA animation";
        stop.description.enabled = animated;
        stop.invoke = [root](int) {
            if (root_is_alive(root)) root->d_accessor.getValue().stop();
        };
        out.push_back(std::move(stop));

        RemoteActionRegistration step;
        step.description.id = prefix + "/step";
        step.description.label = "Go";
        step.description.group = group;
        step.description.description = "Advance SOFA by a number of steps";
        step.description.enabled = !animated;
        step.description.has_int_parameter = true;
        step.description.parameter_label = "Steps";
        step.description.parameter_default = 1;
        step.description.parameter_min = 1;
        step.description.parameter_max = 100000;
        step.invoke = [root](int count) {
            if (!root_is_alive(root)) return;
            count = std::max(1, count);
            for (int i = 0; i < count; ++i) root->d_accessor.getValue().step();
        };
        out.push_back(std::move(step));
    }
    return out;
}

static std::vector<RemoteToolRegistration> sofa_tools()
{
    std::vector<RemoteToolRegistration> out;
    const auto roots = current_roots();
    for (size_t index = 0; index < roots.size(); ++index) {
        SofaRoot* root = roots[index];
        if (!root) continue;
        std::string root_name = root->getName() ? root->getName() : "";
        if (root_name.empty()) root_name = "SofaRoot " + std::to_string(index + 1);
        auto controller = std::make_shared<SofaRemoteSpringController>(root);

        RemoteToolRegistration tool;
        tool.description.id = "sofa/" + std::to_string(index) + "/spring";
        tool.description.label = root_name + " — Spring";
        tool.description.group = "SOFA / " + root_name;
        tool.description.description = "Ctrl+LMB drag: apply a spring to the closest SOFA mechanical particle";
        tool.description.channel = "sofa.spring." + std::to_string(index);
        tool.description.shortcut = "Ctrl+LMB";
        tool.description.poll_interval_ms = 5;
        tool.on_event = [controller](pid_t, const RemotePointerEvent& event) { controller->handle(event); };
        tool.on_deactivate = [controller](pid_t) { controller->deactivate(); };
        out.push_back(std::move(tool));
    }
    return out;
}

static void registerSofaRemoteControls(void) __attribute__((constructor));
static void registerSofaRemoteControls(void)
{
    RemoteActionRegistry::addProvider("assist_sofa_sm.actions", &sofa_actions);
    RemoteToolRegistry::addProvider("assist_sofa_sm.tools", &sofa_tools);
}

static void unregisterSofaRemoteControls(void) __attribute__((destructor));
static void unregisterSofaRemoteControls(void)
{
    // Active registrations hold std::function callbacks implemented by this
    // DSO. Destroy them before the DSO is unloaded.
    RemoteToolRegistry::deactivateClient(0);
    RemoteActionRegistry::removeProvider("assist_sofa_sm.actions");
    RemoteToolRegistry::removeProvider("assist_sofa_sm.tools");
}

} // namespace
} // namespace assist::shared_memory
