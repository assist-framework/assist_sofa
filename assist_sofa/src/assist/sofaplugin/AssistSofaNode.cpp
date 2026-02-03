#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

AssistSofaNode* SofaNodeCreator::create_child(std::string const& name) {
    getSofaObject()->addChild(sofa::core::objectmodel::New<AssistSofaNode>(name));
    return dynamic_cast<AssistSofaNode*>(getSofaObject()->getChild(name));
}

} // namespace assist