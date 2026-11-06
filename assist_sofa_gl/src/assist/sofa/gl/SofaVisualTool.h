#pragma once

#include <assist/gl/visual/VisualTool.h>
#include <assist/gl/GLContext.h>
#include <assist/sofa/gl/SofaTranslationSource.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/ast/AstSaveStatus.h>
#include <sofa/core/objectmodel/BaseData.h>

#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/component/visual/VisualModelImpl.h>
#include <sofa/type/Quat.h>
#include <sofa/simulation/Node.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace assist::sofaplugin {

// Plugin-specific capability adapter: SOFA objects expose their own position
// and mapping semantics, whereas ImGui only knows VisualTool. The owning
// SofaObjectDrawer inherits this class directly; no transform factory,
// registry, RTTI string or SOFA subclass registration is needed.
class SofaVisualTool : public gl::VisualTool {
public:
    explicit SofaVisualTool(sofa::core::objectmodel::BaseObject* object)
        : m_sofaObject(object) {}

    bool beginTransform(Mode mode) override
    {
        if (m_activeMode != Mode::None || !canTransform(mode))
            return false;

        bool started = false;
        switch (mode) {
        case Mode::Translate: started = beginTranslation(); break;
        case Mode::Rotate:    started = beginRotation();    break;
        case Mode::Scale:     started = beginScale();       break;
        case Mode::None: break;
        }
        if (started) {
            m_activeMode = mode;
            captureEditedFields();
        }
        return started;
    }

    void endTransform(bool commit) override
    {
        switch (m_activeMode) {
        case Mode::Translate: endTranslation(commit); break;
        case Mode::Rotate:    endRotation(commit);    break;
        case Mode::Scale:     endScale(commit);       break;
        case Mode::None: return;
        }
        if (commit) markCommittedFields();
        m_transformFieldCounters.clear();
        m_activeMode = Mode::None;
    }

    // The selected SOFA visual can be mapped through several levels.
    // Resolve its declared mapping inputs to an independent mechanical DOF
    // source instead of editing a mapped output or assuming a parent node.
    sofa::core::behavior::BaseMechanicalState* translationState() const
    {
        return translationSourceForObject(m_sofaObject);
    }

    // Free VisualModelImpl meshes have editable coordinates even without a
    // mechanical state. Never edit an output of a SOFA Mapping directly.
    sofa::component::visual::VisualModelImpl* independentVisual() const
    {
        auto* visual = dynamic_cast<sofa::component::visual::VisualModelImpl*>(m_sofaObject);
        if (!visual || visual->getSize() == 0)
            return nullptr;
        return directMappingInputs(visual).first ? nullptr : visual;
    }

    Capabilities transformCapabilities() const override
    {
        // The SOFA specialization opts in only when the underlying object
        // has a single editable mechanical source or independent visual DOFs.
        // SOFA subclasses (including VisualModelImpl/OglModel and linked CUDA
        // renderers) are resolved here without a new factory registration.
        return translationState() || independentVisual()
            ? capability(Mode::Translate) | capability(Mode::Rotate) |
              capability(Mode::Scale)
            : 0u;
    }

    Vec3d transformPivot() const override
    {
        if (!transformCapabilities()) return Vec3d(0.0, 0.0, 0.0);

        if (auto* visual =
                dynamic_cast<sofa::component::visual::VisualModelImpl*>(m_sofaObject)) {
            const auto& positions = visual->m_positions.getValue();
            if (!positions.empty()) {
                const double limit = std::numeric_limits<double>::max();
                Vec3d min(limit, limit, limit);
                Vec3d max(-limit, -limit, -limit);
                for (const auto& p : positions) {
                    for (int j = 0; j < 3; ++j) {
                        min[j] = std::min(min[j], double(p[j]));
                        max[j] = std::max(max[j], double(p[j]));
                    }
                }
                return (min + max) * 0.5;
            }
        }

        // CUDA visual renderers have their own BBox and link to State, but
        // do not derive from VisualModelImpl or store visual positions.
        auto* object = m_sofaObject;
        if (object->findLink("state")) {
            const auto& bbox = object->f_bbox.getValue();
            const auto* low = bbox.minBBoxPtr();
            const auto* high = bbox.maxBBoxPtr();
            bool finite = true;
            for (int axis = 0; axis < 3; ++axis)
                finite &= std::isfinite(low[axis]) &&
                          std::isfinite(high[axis]) &&
                          low[axis] <= high[axis];
            if (finite)
                return Vec3d((low[0] + high[0]) * 0.5,
                             (low[1] + high[1]) * 0.5,
                             (low[2] + high[2]) * 0.5);
        }

        auto* state = translationState();
        if (!state) return Vec3d(0, 0, 0);
        const double limit = std::numeric_limits<double>::max();
        Vec3d min(limit, limit, limit);
        Vec3d max(-limit, -limit, -limit);
        for (sofa::Index i = 0; i < state->getSize(); ++i) {
            const Vec3d p(state->getPX(i), state->getPY(i), state->getPZ(i));
            for (int j = 0; j < 3; ++j) {
                min[j] = std::min(min[j], p[j]);
                max[j] = std::max(max[j], p[j]);
            }
        }
        return (min + max) * 0.5;
    }


    bool beginTranslation()
    {
        if (m_translationState || m_translationVisual || m_rotating || m_scaling) return false;
        m_translationState = translationState();
        if (!m_translationState) m_translationVisual = independentVisual();
        m_appliedTranslation = Vec3d(0, 0, 0);
        return m_translationState || m_translationVisual;
    }

    void previewTranslation(const Vec3d& absoluteDelta) override
    {
        if ((!m_translationState && !m_translationVisual) ||
            (m_translationState && translationState() != m_translationState) ||
            (m_translationVisual && independentVisual() != m_translationVisual))
            return;
        const auto dx = absoluteDelta[0] - m_appliedTranslation[0];
        const auto dy = absoluteDelta[1] - m_appliedTranslation[1];
        const auto dz = absoluteDelta[2] - m_appliedTranslation[2];
        if (m_translationState)
            m_translationState->applyTranslation(dx, dy, dz);
        else
            m_translationVisual->applyTranslation(dx, dy, dz);
        m_appliedTranslation = absoluteDelta;
        refreshAfterEdit();
    }

    void endTranslation(bool commit)
    {
        if (!commit && ((m_translationState && translationState() == m_translationState) ||
                        (m_translationVisual && independentVisual() == m_translationVisual))) {
            const Vec3d restore = m_appliedTranslation * -1.0;
            if (m_translationState)
                m_translationState->applyTranslation(restore[0], restore[1], restore[2]);
            else
                m_translationVisual->applyTranslation(restore[0], restore[1], restore[2]);
            refreshAfterEdit();
        }
        m_translationState = nullptr;
        m_translationVisual = nullptr;
        m_appliedTranslation = Vec3d(0, 0, 0);
    }

    bool beginRotation()
    {
        if (m_rotating || m_scaling || m_translationState || m_translationVisual) return false;
        m_rotationState = translationState();
        if (!m_rotationState) m_rotationVisual = independentVisual();
        if (!m_rotationState && !m_rotationVisual) return false;
        m_rotationPivot = transformPivot();
        m_appliedRotation = sofa::type::Quat<SReal>::identity();
        m_rotating = true;
        return true;
    }

    void previewRotation(const Vec3d& axis, double absoluteAngle) override
    {
        if (!m_rotating ||
            (m_rotationState && translationState() != m_rotationState) ||
            (m_rotationVisual && independentVisual() != m_rotationVisual))
            return;
        if (!std::isfinite(absoluteAngle) ||
            !std::isfinite(axis[0]) || !std::isfinite(axis[1]) || !std::isfinite(axis[2]))
            return;
        const double length = std::sqrt(axis[0]*axis[0] + axis[1]*axis[1] + axis[2]*axis[2]);
        if (length < 1.0e-9) return;
        const sofa::type::Vec<3, SReal> unit(
            axis[0]/length, axis[1]/length, axis[2]/length);
        const sofa::type::Quat<SReal> target(unit, SReal(absoluteAngle));
        const auto step = target * m_appliedRotation.inverse();
        applyRotationAroundPivot(step);
        m_appliedRotation = target;
        refreshAfterEdit();
    }

    void endRotation(bool commit)
    {
        if (m_rotating && !commit &&
            ((m_rotationState && translationState() == m_rotationState) ||
             (m_rotationVisual && independentVisual() == m_rotationVisual))) {
            applyRotationAroundPivot(m_appliedRotation.inverse());
            refreshAfterEdit();
        }
        m_rotating = false;
        m_rotationState = nullptr;
        m_rotationVisual = nullptr;
        m_appliedRotation = sofa::type::Quat<SReal>::identity();
    }

    bool beginScale()
    {
        if (m_scaling || m_rotating || m_translationState || m_translationVisual) return false;
        m_scaleState = translationState();
        if (!m_scaleState) m_scaleVisual = independentVisual();
        if (!m_scaleState && !m_scaleVisual) return false;
        m_scalePivot = transformPivot();
        m_appliedScale = Vec3d(1.0, 1.0, 1.0);
        m_scaling = true;
        return true;
    }

    void previewScale(const Vec3d& absoluteFactors) override
    {
        if (!m_scaling ||
            (m_scaleState && translationState() != m_scaleState) ||
            (m_scaleVisual && independentVisual() != m_scaleVisual)) return;

        Vec3d increment;
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(absoluteFactors[i]) || absoluteFactors[i] <= 0.0) return;
            increment[i] = absoluteFactors[i] / m_appliedScale[i];
        }
        applyScaleAroundPivot(increment);
        m_appliedScale = absoluteFactors;
        refreshAfterEdit();
    }

    void endScale(bool commit)
    {
        if (m_scaling && !commit &&
            ((m_scaleState && translationState() == m_scaleState) ||
             (m_scaleVisual && independentVisual() == m_scaleVisual))) {
            applyScaleAroundPivot(Vec3d(1.0 / m_appliedScale[0],
                                        1.0 / m_appliedScale[1],
                                        1.0 / m_appliedScale[2]));
            refreshAfterEdit();
        }
        m_scaling = false;
        m_scaleState = nullptr;
        m_scaleVisual = nullptr;
        m_appliedScale = Vec3d(1.0, 1.0, 1.0);
    }

private:
    // Record source geometry counters once per gesture, not on every preview.
    void captureEditedFields() {
        m_transformFieldCounters.clear();
        auto* state = translationState();
        auto* object = state
            ? dynamic_cast<sofa::core::objectmodel::BaseObject*>(state)
            : static_cast<sofa::core::objectmodel::BaseObject*>(independentVisual());
        if (!object) return;
        for (auto* field : object->getDataFields()) {
            if (!field) continue;
            const auto& name = field->getName();
            if (name == "position" || name == "rest_position" ||
                name == "restPosition" || name == "translation" ||
                name == "rotation" || name == "scale3d")
                m_transformFieldCounters.emplace_back(field, field->getCounter());
        }
    }

    void markCommittedFields() {
        for (const auto& [field, counter] : m_transformFieldCounters) {
            if (field && field->getCounter() != counter) {
                if (auto* wrapped = sofaplugin::toAssistData(field))
                    ast::AstSaveStatus::markUserEdited(wrapped);
            }
        }
    }

    void applyScaleAroundPivot(const Vec3d& factor)
    {
        auto translate = [&](const Vec3d& offset) {
            if (m_scaleState)
                m_scaleState->applyTranslation(offset[0], offset[1], offset[2]);
            else if (m_scaleVisual)
                m_scaleVisual->applyTranslation(offset[0], offset[1], offset[2]);
        };
        translate(m_scalePivot * -1.0);
        if (m_scaleState)
            m_scaleState->applyScale(factor[0], factor[1], factor[2]);
        else if (m_scaleVisual)
            m_scaleVisual->applyScale(factor[0], factor[1], factor[2]);
        translate(m_scalePivot);
    }

    void refreshAfterEdit()
    {
        // A paused simulation does not execute the normal mapping visitor.
        // The render model must see the new source coordinates immediately.
        updateRenderedMappingChain(m_sofaObject);
        gl::GLContext::getGlContext()->requestBBoxRecompute();
    }

    void applyRotationAroundPivot(const sofa::type::Quat<SReal>& q)
    {
        auto translate = [&](const Vec3d& delta) {
            if (m_rotationState)
                m_rotationState->applyTranslation(delta[0], delta[1], delta[2]);
            else if (m_rotationVisual)
                m_rotationVisual->applyTranslation(delta[0], delta[1], delta[2]);
        };
        translate(m_rotationPivot * -1.0);
        if (m_rotationState) m_rotationState->applyRotation(q);
        else if (m_rotationVisual) m_rotationVisual->applyRotation(q);
        translate(m_rotationPivot);
    }


private:
    sofa::core::objectmodel::BaseObject* m_sofaObject = nullptr; // owner is the SOFA wrapper
    Mode m_activeMode = Mode::None;
    std::vector<std::pair<sofa::core::objectmodel::BaseData*, long>> m_transformFieldCounters;
    sofa::core::behavior::BaseMechanicalState* m_translationState = nullptr;
    sofa::component::visual::VisualModelImpl* m_translationVisual = nullptr;
    Vec3d m_appliedTranslation = Vec3d(0, 0, 0);
    sofa::core::behavior::BaseMechanicalState* m_rotationState = nullptr;
    sofa::component::visual::VisualModelImpl* m_rotationVisual = nullptr;
    Vec3d m_rotationPivot = Vec3d(0, 0, 0);
    sofa::type::Quat<SReal> m_appliedRotation = sofa::type::Quat<SReal>::identity();
    bool m_rotating = false;
    sofa::core::behavior::BaseMechanicalState* m_scaleState = nullptr;
    sofa::component::visual::VisualModelImpl* m_scaleVisual = nullptr;
    Vec3d m_scalePivot = Vec3d(0, 0, 0);
    Vec3d m_appliedScale = Vec3d(1, 1, 1);
    bool m_scaling = false;

};

} // namespace assist::sofaplugin
