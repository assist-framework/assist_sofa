#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

sofaplugin::AssistSofaNode* AssistSofaNodeWrapper::add_node(const char* name)
{
    auto node = boost::intrusive_ptr<AssistSofaNode>();
    auto sofa_node = boost::dynamic_pointer_cast<sofa::core::objectmodel::BaseNode>(node);
    getSofaObject()->addChild(sofa_node);
    sofa_node->setName(name);
    return node.get();
}

} // namespace assist
