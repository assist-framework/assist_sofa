#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/camera/BaseCamera.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/RequiredPlugin.h>

#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/simulation/events/UpdateMappingEndEvent.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/simulation/VectorOperations.h>
#include <sofa/core/behavior/MultiVec.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/sofa/gl/SofaDisplayFlag.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::sofaplugin {

class SofaContextDrawer : public gl::VisualModel<AssistSofaContext> {
public:

    SofaContextDrawer(AssistSofaContext * p)
    : gl::VisualModel<AssistSofaContext>(p)
    {}

    Iterable<BaseVisualModel> getChilds() override {
        auto res = core::makeMultiIterable<BaseVisualModel>();

        res.addFilter(m_object->child,[](auto sofa) -> BaseVisualModel * {
            auto assist = sofaplugin::toAssistNode(sofa);
            if (! assist) return NULL;
            return assist::gl::to_gl(assist);
        });

        res.addFilter(m_object->object,[](auto sofa) -> BaseVisualModel * {
            auto assist = sofaplugin::toAssistObject(sofa);
            if (! assist) return NULL;
            return assist::gl::to_gl(assist);
        });

        return res;
    }

    void init(gl::VisualFlags * flag) override {
        flag->get<SofaDisplayFlag>();
        sofa::simulation::VisualInitVisitor vv(sofa::core::visual::VisualParams::defaultInstance());
        auto * sofa = getThis();
        vv.execute ( sofa );
    }

    void preDraw(gl::VisualFlags * flag) override {
        auto f = flag->get<SofaDisplayFlag>();
        f->update_sofa_params();

        auto * sofa = getThis();
        sofa::simulation::UpdateVisualContextVisitor vup( f->getVParams());
        vup.execute ( sofa );
    }

};

}
