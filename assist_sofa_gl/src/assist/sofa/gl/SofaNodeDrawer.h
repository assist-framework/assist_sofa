#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/gl/camera/BaseCamera.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/RequiredPlugin.h>
#include <sofa/gl/DrawToolGL.h>
#include <sofa/core/visual/VisualModel.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/simulation/events/UpdateMappingEndEvent.h>
#include <sofa/core/behavior/BaseMechanicalState.h>
#include <sofa/simulation/VectorOperations.h>
#include <sofa/core/behavior/MultiVec.h>
#include <assist/gl/visual/OpenglFactory.h>

namespace assist::sofaplugin {

class AssistNodeDrawer : public gl::VisualModel<sofaplugin::AssistSofaNode> {
public:
    typedef std::shared_ptr<AssistNodeDrawer> SPtr;
    AssistNodeDrawer(sofaplugin::AssistSofaNode * node) : gl::VisualModel<sofaplugin::AssistSofaNode>(node) {}

    Iterable<BaseVisualModel> getChilds() override {
        auto res = core::makeMultiIterable<BaseVisualModel>();
        res.addFilter(m_object->getSofaObject()->child,[](auto sofa) -> BaseVisualModel * {
            auto * wrapper = sofaplugin::toAssistNode(sofa);
            return wrapper ? assist::gl::to_gl(wrapper) : nullptr;
        });
        res.addFilter(m_object->getSofaObject()->object,[](auto sofa) -> BaseVisualModel * {
            auto * wrapper = sofaplugin::toAssistObject(sofa);
            return wrapper ? assist::gl::to_gl(wrapper) : nullptr;
        });
        return res;
    }
};

class SofaNodeDrawer : public gl::VisualModel<sofaplugin::AssistSofaNodeWrapper> {
public:
    typedef std::shared_ptr<SofaNodeDrawer> SPtr;

    SofaNodeDrawer(sofaplugin::AssistSofaNodeWrapper * p)
    : gl::VisualModel<sofaplugin::AssistSofaNodeWrapper>(p) {}

    Iterable<BaseVisualModel> getChilds() override {
        auto res = core::makeMultiIterable<BaseVisualModel>();

        res.addFilter(m_object->getSofaObject()->child,[](auto sofa) -> BaseVisualModel * {
            auto assist = sofaplugin::toAssistNode(sofa);
            if (! assist) return NULL;
            return assist::gl::to_gl(assist);
        });

        res.addFilter(m_object->getSofaObject()->object,[](auto sofa) -> BaseVisualModel * {
            auto assist = sofaplugin::toAssistObject(sofa);
            if (! assist) return NULL;
            return assist::gl::to_gl(assist);
        });

        return res;
    }

    const char *getName() const override {
        return m_object->getSofaObject()->getName().c_str();
    }

    std::string getClassName() const override
    {
        return core::helper::NameDecoder::decodeClassName(typeid(sofa::simulation::Node));
    }

    std::string getGlClassName() const override
    {
        return core::helper::NameDecoder::decodeClassName(typeid(sofa::simulation::Node));
    }

};

}
