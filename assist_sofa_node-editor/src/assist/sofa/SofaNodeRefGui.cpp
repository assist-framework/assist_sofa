#include <assist/sofa/SofaNodeRefGui.h>

namespace assist::visual {

void SofaNodeRefGui::buildFrame(FrameNode& frame) const {
    if (frame.configured) return;
    frame.configured = true;
    frame.layout = getLayout();
    frame.contextCanvas = frame.layout == FrameNodeLayout::ChildCanvas;
    frame.layoutPolicy = FrameLayoutPolicy::Continuous;
    frame.gui = const_cast<SofaNodeRefGui*>(this);
    frame.actionGui = const_cast<SofaAttachedPlaceHolder*>(&m_in_tree);
    frame.frameId = m_ID;
    frame.placeholderId = m_in_tree.getId();
    frame.title = m_node->getName();
    frame.resolveColor = [](BaseNodeViewer*) { return Vec4f(1.0, 0.3, 0.0, 0.9); };
    frame.detached = m_node->isDetached();
    auto* self = const_cast<SofaNodeRefGui*>(this);
    frame.expandable = true;
    frame.expanded = isExpanded();
    frame.setExpanded = [self](bool expanded) {
        if (expanded) self->expand(); else self->shrink();
    };
    frame.translatePersistent = [self](Vec2d offset) { self->translate(offset); };

    for (auto* value : m_node->getConnectable()) frame.addPin(value);
    if (auto* tasks = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto* task : tasks->getTasks()) {
            frame.addPin(task);
            for (auto* input : task->get_inputs())
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    frame.addPin(owner, false);
            for (auto* output : task->getOutputSignals()) frame.addPin(output, false);
        }
    }
    frame.finalizePins();

    std::unordered_set<core::BaseConnectable*> external;
    const_cast<SofaNodeRefGui*>(this)->find_external(m_node, external);
    for (auto* value : external) {
        if (auto* pin = NodeEditor::toPinGui(value)) {
            for (auto* socket : pin->input_sockets()) frame.externalInputs.push_back(socket);
            for (auto* socket : pin->output_sockets()) frame.externalOutputs.push_back(socket);
        }
    }

    if (frame.layout == FrameNodeLayout::NoLayout) return;
    const bool freeChildren = frame.layout == FrameNodeLayout::ChildCanvas;
    auto* sofaNode = m_node->getSofaObject();
    unsigned freeIndex = 0;
    for (auto& object : sofaNode->object) {
        if (!object || object->getClassName() == "RequiredPlugin") continue;
        if (auto* objectGui = getGuiObject(object.get())) {
            if (freeChildren && !objectGui->hasInitializedPosition())
                objectGui->setPosition(30 + (freeIndex % 2) * 260, 30 + (freeIndex / 2) * 140);
            ++freeIndex;
            FrameNode& child = frame.addChild(freeChildren ? FrameNodeLayout::NoLayout : FrameNodeLayout::TreeLeaf, objectGui);
            objectGui->buildFrame(child);
            child.layout = freeChildren ? FrameNodeLayout::NoLayout : FrameNodeLayout::TreeLeaf;
        }
    }
    for (auto& childNode : sofaNode->child) {
        if (!childNode) continue;
        if (auto* childGui = getGuiNode(childNode.get())) {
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

} // namespace assist::visual
