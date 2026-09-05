#include <assist/visual/NodeGuiFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::visual {

void SofaRootNodeGui::buildFrame(FrameNode& frame) const {
    if (frame.configured) return;
    GeneralNodeGui::buildFrame(frame);
    auto* self = const_cast<SofaRootNodeGui*>(this);
    frame.configured = true;
    frame.layout = FrameNodeLayout::TreeRoot;
    frame.layoutPolicy = FrameLayoutPolicy::Continuous;
    frame.title = m_node->getName();
    frame.subtitle = "SofaRoot";
    frame.expandable = true;
    frame.expanded = isExpanded();
    frame.setExpanded = [self](bool expanded) {
        if (expanded) self->expand(); else self->shrink();
    };

    for (auto* value : m_node->getConnectable()) frame.addPin(value);
    frame.finalizePins();

    std::unordered_set<core::BaseConnectable*> external;
    const_cast<SofaRootNodeGui*>(this)->find_external(m_node, external);
    for (auto* value : external) {
        if (auto* pin = NodeEditor::toPinGui(value)) {
            for (auto* socket : pin->input_sockets()) frame.externalInputs.push_back(socket);
            for (auto* socket : pin->output_sockets()) frame.externalOutputs.push_back(socket);
        }
    }

    auto* root = m_node->getSofaObject();
    for (auto& object : root->object) {
        if (!object || object->getClassName() == "RequiredPlugin") continue;
        if (auto* objectGui = const_cast<SofaRootNodeGui*>(this)->getGuiObject(object.get())) {
            FrameNode& child = frame.addChild(FrameNodeLayout::TreeLeaf, nullptr, objectGui);
            objectGui->buildFrame(child);
        }
    }
    for (auto& childNode : root->child) {
        if (!childNode) continue;
        if (auto* childGui = const_cast<SofaRootNodeGui*>(this)->getGuiNode(childNode.get())) {
            FrameNode* child = nullptr;
            for (FrameNode* existing : frame.children)
                if (existing && existing->gui == childGui) { child = existing; break; }
            if (!child) child = &frame.addChild(FrameNodeLayout::TreeBranch, childGui);
            childGui->buildFrame(*child);
        }
    }
}

static BaseNodeGui* create_sofa_root(sofaplugin::SofaRoot* root) {
    return new SofaRootNodeGui(root);
}

static NodePinGui* create_sofa_wrapper(sofaplugin::AssistSofaParamsWrapper* sofa) {
    auto* result = new SofaWrapperGui(sofa);
    result->setVisible(false);
    return result;
}

static BaseNodeGui* create_sofa_context(sofaplugin::AssistSofaContext* root) {
    return new SofaNodeRefGui(root);
}

static void initPlugin() __attribute__((constructor));
static void initPlugin() {
    NodeGuiFactory::add<sofaplugin::AssistSofaContext>(&create_sofa_context);
    NodeGuiFactory::add<sofaplugin::SofaRoot>(&create_sofa_root);
    PinFactory::add<sofaplugin::AssistSofaParamsWrapper>(&create_sofa_wrapper);
}

} // namespace assist::visual
