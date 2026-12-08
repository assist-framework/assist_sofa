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

#include <unordered_set>
#include <utility>
#include <vector>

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
    bool participatesInStandaloneBenchmark() const override { return false; }

    std::type_index getCategoryType() const override {
        return typeid(SofaNodeCategory);
    }

    bool isChild(core::BaseConnectableOwner *o) override {
        return SofaRoot::isChild(o) || core::SimpleTaskNode::isChild(o);
    }

    const char * getName() const override { return SofaRoot::getName(); }

    Iterable<core::BaseConnectable> getConnectable() const override {
        // AssistSofaContext is the public union of two independently composed
        // owners. Omitting SimpleTaskNode's connectables hides its data/task
        // interface from the merged node-editor boundary.
        std::vector<core::BaseConnectable*> connectables;
        std::unordered_set<core::BaseConnectable*> seen;
        auto appendUnique = [&](const auto& range) {
            for (auto* connectable : range) {
                if (connectable && seen.insert(connectable).second)
                    connectables.push_back(connectable);
            }
        };
        appendUnique(SofaRoot::getConnectable());
        appendUnique(core::SimpleTaskNode::getConnectable());
        return core::makeContainerIterable<core::BaseConnectable>(std::move(connectables));
    }

    using core::SimpleTaskNode::getLinks;
};

}
