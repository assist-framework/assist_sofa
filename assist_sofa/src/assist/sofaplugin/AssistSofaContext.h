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

#include <assist/core/helper/AdvancedTimer.h>
#include <sofa/simulation/Simulation.h>
#include <sofa/helper/AdvancedTimer.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace sofa::helper {

extern void setCurRecords(type::vector<Record>* ptr);

}

namespace assist::sofaplugin {

/**
 * @brief A helper class to bring SimpleTaskNode and SofaRoot together, while handling function collision.
 */
class AssistSofaContext : public virtual core::SimpleTaskNode
                        , public virtual SofaRoot {
public:

    bool isChild(core::BaseConnectableOwner *o) override {
        return SofaRoot::isChild(o) || core::SimpleTaskNode::isChild(o);
    }

    const char * getName() const override { return SofaRoot::getName(); }

    const std::type_info& getTypeInfo() const override { return typeid(AssistSofaContext); }

    // core::ContainerContext * getContainerContext() const override { return core::SimpleTaskNode::getContainerContext(); }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
            .add(SofaRoot::getConnectable());
            // .add(core::SimpleTaskNode::getConnectable());
    }
};

}

