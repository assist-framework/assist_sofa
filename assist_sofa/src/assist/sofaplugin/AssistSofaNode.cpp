#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

sofaplugin::AssistSofaNode * AssistSofaNodeWrapper::add_node(const char* name)
{
    auto new_node = sofa::core::objectmodel::New<sofaplugin::AssistSofaNode>();
    if(strlen(name) > 0)
        new_node->setName(name);
    else
        new_node->setName("Node");
    getSofaObject()->addChild(new_node);
    return boost::dynamic_pointer_cast<sofaplugin::AssistSofaNode>(new_node).get();
}

 core::ContainerContext * AssistSofaNode::getContainerContext() const {
    return dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext())->getContainerContext();
}

} // namespace assist
