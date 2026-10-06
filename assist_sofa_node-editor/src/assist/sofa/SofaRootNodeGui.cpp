#include <assist/visual/NodeGuiFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::visual {

void SofaRootNodeGui::buildFrame(FrameNode& frame) const {
    if (frame.configured) return;
    GeneralNodeGui::buildFrame(frame);
    auto* self = const_cast<SofaRootNodeGui*>(this);
    frame.configured = true;
    frame.layout = getLayout();
    frame.contextCanvas = frame.layout == FrameNodeLayout::ChildCanvas;
    frame.title = m_node->getName();
    frame.subtitle = "SofaRoot";
    frame.resolveColor = [](BaseNodeViewer*) { return Vec4f(1.0, 0.3, 0.0, 0.9); };
    frame.expandable = true;
    frame.expanded = isExpanded();
    frame.setExpanded = [self](bool expanded) {
        if (expanded) self->expand(); else self->shrink();
    };
    frame.restrictSignalSources = true;
    frame.includeForcedSignalSources = true;
    frame.taskProjectionShowsChildren = false;

    std::unordered_set<core::BaseConnectable*> external;
    const_cast<SofaRootNodeGui*>(this)->find_external(m_node, external);
    for (auto* value : external) {
        if (auto* owner = dynamic_cast<core::InternalDataOwner*>(value))
            if (auto* record = frame.addPin(owner, false))
                frame.signalSourcePins.push_back(record);
        if (auto* pin = NodeEditor::toPinGui(value)) {
            for (auto* socket : pin->input_sockets()) frame.externalInputs.push_back(socket);
            for (auto* socket : pin->output_sockets()) frame.externalOutputs.push_back(socket);
        }
    }

    if (frame.layout == FrameNodeLayout::NoLayout) return;
    const bool freeChildren = frame.layout == FrameNodeLayout::ChildCanvas;
    auto* root = m_node->getSofaObject();
    unsigned freeIndex = 0;
    for (auto& object : root->object) {
        if (!object || object->getClassName() == "RequiredPlugin") continue;
        if (auto* objectGui = const_cast<SofaRootNodeGui*>(this)->getGuiObject(object.get())) {
            if (freeChildren && !objectGui->hasInitializedPosition())
                objectGui->setPosition(30 + (freeIndex % 2) * 260, 30 + (freeIndex / 2) * 140);
            ++freeIndex;
            FrameNode& child = frame.addChild(freeChildren ? objectGui->getLayout() : FrameNodeLayout::TreeLeaf, objectGui);
            objectGui->buildFrame(child);
            child.layout = freeChildren ? objectGui->getLayout() : FrameNodeLayout::TreeLeaf;
        }
    }
    for (auto& childNode : root->child) {
        if (!childNode) continue;
        if (auto* childGui = const_cast<SofaRootNodeGui*>(this)->getGuiNode(childNode.get())) {
            if (freeChildren && !childGui->hasInitializedPosition())
                childGui->setPosition(30 + (freeIndex % 2) * 260, 30 + (freeIndex / 2) * 140);
            ++freeIndex;
            FrameNode* child = nullptr;
            for (FrameNode* existing : frame.children)
                if (existing && existing->gui == childGui) { child = existing; break; }
            if (!child) child = &frame.addChild(childGui->getLayout(), childGui);
            childGui->buildFrame(*child);
            if (!freeChildren) child->layout = FrameNodeLayout::TreeBranch;
            if (freeChildren) child->expanded = true;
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
