#pragma once

#include <assist/core/model/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseComponent.h>
#include <sofa/simulation/MutationListener.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

class AssistSofaContext : public virtual core::SimpleTaskNode
                        , public virtual AssistSofaNodeWrapper
                        , public sofa::simulation::Node {
public:
    AssistSofaContext()
    : m_sofa_ownership(this){
        addListener(this);
    }

    const char * getName() const override { return core::BaseNode::getName(); }

    const std::type_info& getTypeInfo() const override { return typeid(AssistSofaContext); }

    core::ContainerContext * getContainerContext() const override { return core::SimpleTaskNode::getContainerContext(); }

    inline void setName(const std::string & name) {
        core::BaseNode::setName(name);
        sofa::simulation::Node::setName(core::BaseNode::getName());
    }

    sofa::simulation::Node * getSofaObject() const override { return m_sofa_ownership.get(); }


    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(m_sofa_ownership->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                    return (core::BaseConnectable*) sofaplugin::toAssistData(data);
                })
                .add(getConnectableParams())
                .addContainer(m_links)
                .addContainer(m_data_out)
                .addContainer(getOutputSignals())
                ;
    }

private:
    sofa::simulation::Node::SPtr m_sofa_ownership;
};

}

