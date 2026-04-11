#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/model/Context.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class AssistSofaContext : public core::BaseNodeContext, public sofa::simulation::Node {
public:

    AssistSofaContext()
    : m_sofa_ownership(this){}

    static const char * getDescription() { return R"md("Assist Context Sofa accepting sofa nodes")md"; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return assist::core::BaseNode::getName(); }

    ContainerContext * getParent() const override { return m_context; }

    bool isDynamicExport() override { return false; }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeEmptyIterable<core::BaseConnectable>();
    }

private:
    sofa::simulation::Node::SPtr m_sofa_ownership;
};


}

