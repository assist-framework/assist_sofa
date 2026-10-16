#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <assist/sofa/gl/SofaDisplayFlag.h>
#include <assist/sofa/gl/SofaVisualTool.h>
#include <assist/gl/GLContext.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/core/visual/VisualParams.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/core/visual/Shader.h>
#include <sofa/core/topology/Topology.h>
#include <sofa/simulation/Node.h>
#include <sofa/component/visual/VisualModelImpl.h>

#include <sofa/gl/DrawToolGL.h>

#include <algorithm>
#include <limits>
#include <cmath>


namespace assist::sofaplugin {

class SofaObjectDrawer
    : public gl::VisualModel<sofaplugin::AssistSofaObjectWrapper>
    , public SofaVisualTool {
public:

    typedef std::shared_ptr<SofaObjectDrawer> SPtr;

    SofaObjectDrawer(sofaplugin::AssistSofaObjectWrapper *o)
        : gl::VisualModel<sofaplugin::AssistSofaObjectWrapper>(o)
        , SofaVisualTool(o->getSofa())
    {
        addDisplayCategory("SOFA", true);
        // Native SOFA topologies are diagnostic overlays, hidden by default.
        if (dynamic_cast<sofa::core::topology::Topology*>(o->getSofa()))
            addDisplayCategory("Topology", false);
    }

public:
    void computeBBox(assist::gl::BoundingBox &bbox) override
    {
        getThis()->getSofa()->computeBBox(
            sofa::core::ExecParams::defaultInstance());

        const auto &bbox_sofa = getThis()->getSofa()->f_bbox.getValue();

        if (bbox_sofa.isValid()) {
            bbox.include(Vector3(bbox_sofa.minBBoxPtr()));
            bbox.include(Vector3(bbox_sofa.maxBBoxPtr()));
        }
    }

    std::string getClassName() const override
    {
        return m_object->getSofa()->getClassName();
    }

    void init(gl::VisualFlags *flag) override
    {
        flag->get<SofaDisplayFlag>();

        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::component::visual::VisualModelImpl *>(sofa)) {
            v->initVisual(sofa::core::visual::VisualParams::defaultInstance());
            v->updateBuffers();
        }
        else if (auto *v =
                 dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            // Needed for SurfaceXRayRenderer because it is a VisualModel
            // and not a VisualModelImpl.
            v->initVisual(sofa::core::visual::VisualParams::defaultInstance());
        }
    }

    void preDraw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {

            /*
             * Buffers only need to be updated during the normal rendering pass.
             * During the outline pass we still execute fwdDraw() because some
             * SOFA visual models use it to establish rendering state required
             * by drawVisual().
             */
            if (!flag->selectionMaskPass)
                v->updateVisual(flag->get<SofaDisplayFlag>()->getVParams());

            v->fwdDraw(flag->get<SofaDisplayFlag>()->getVParams());
        }
    }

    void draw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            auto * shader = activeShader(sofa);
            if (shader) shader->start();
            v->drawVisual(flag->get<SofaDisplayFlag>()->getVParams());
            if (shader) shader->stop();
        }
        else {
            sofa->draw(flag->get<SofaDisplayFlag>()->getVParams());
        }
    }

    void drawTransparent(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            auto * shader = activeShader(sofa);
            if (shader) shader->start();
            v->drawTransparent(flag->get<SofaDisplayFlag>()->getVParams());
            if (shader) shader->stop();
        }
    }

    void postDraw(gl::VisualFlags *flag) override
    {
        sofa::core::objectmodel::BaseObject *sofa = getThis()->getSofa();

        if (auto *v =
            dynamic_cast<sofa::core::visual::VisualModel *>(sofa)) {
            v->bwdDraw(flag->get<SofaDisplayFlag>()->getVParams());
        }
    }

    static sofa::core::visual::Shader * activeShader(sofa::core::objectmodel::BaseObject * object) {
        auto * node = dynamic_cast<sofa::simulation::Node *>(object->getContext());
        auto * shader = node ? node->getShader() : nullptr;
        return shader && shader->isActive() ? shader : nullptr;
    }


public:
    static sofa::gl::DrawToolGL *getDrawTools()
    {
        static sofa::gl::DrawToolGL s_drawTools;
        return &s_drawTools;
    }
};

}
