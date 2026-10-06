#include <assist/sofa/SofaNodeRefGui.h>

namespace assist::visual {

void SofaNodeRefGui::buildFrame(FrameNode& frame) const {
    // Keep this guard for compatibility with legacy callers that may still call
    // buildFrame() explicitly after FrameNode::addChild(). FrameGraph/addChild()
    // remain responsible for the actual frame lifecycle.
    if (frame.configured) return;
    frame.configured = true;

    auto* self = const_cast<SofaNodeRefGui*>(this);

    frame.layout = getLayout();
    frame.contextCanvas = frame.layout == FrameNodeLayout::ChildCanvas;

    frame.gui = self;

    // The real GUI is the default action target.
    //
    // The tree placeholder is only a presentation helper for an attached
    // TreeBranch. A parent that projects this node as a TreeBranch passes
    // &m_in_tree explicitly to FrameNode::addChild().
    //
    // In particular, ChildCanvas must use SofaNodeRefGui itself so generic
    // drag/resize/double-click dispatch does not end up in the placeholder's
    // intentionally empty dragAction()/resizeAction().
    frame.actionGui = self;

    frame.frameId = m_ID;
    frame.placeholderId = m_in_tree.getId();
    frame.title = m_node->getName();
    frame.resolveColor = [](BaseNodeViewer*) {
        return Vec4f(1.0, 0.3, 0.0, 0.9);
    };
    frame.detached = m_node->isDetached();
    frame.restrictSignalSources = true;
    frame.includeForcedSignalSources = true;
    frame.taskProjectionShowsChildren = false;

    // Expansion behavior is intentionally NOT implemented here.
    // EditorFrameGraph::bindNodeCapabilities() is the single bridge from
    // ExpandableNodeGui to FrameNode::{expandable, expanded, setExpanded}.
    // This buildFrame() only describes the SOFA frame contents/presentation.

    frame.translatePersistent = [self](Vec2d offset) {
        self->translate(offset);
    };

    for (auto* value : m_node->getConnectable())
        frame.addPin(value);

    if (auto* tasks = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto* task : tasks->getTasks()) {
            frame.addPin(task);

            for (auto* input : task->get_inputs()) {
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    frame.addPin(owner, false);
            }

            for (auto* output : task->getOutputSignals())
                frame.addPin(output, false);
        }
    }

    frame.finalizePins();

    std::unordered_set<core::BaseConnectable*> external;
    self->find_external(m_node, external);

    for (auto* value : external) {
        if (auto* owner = dynamic_cast<core::InternalDataOwner*>(value))
            if (auto* record = frame.addPin(owner, false))
                frame.signalSourcePins.push_back(record);
        if (auto* pin = NodeEditor::toPinGui(value)) {
            for (auto* socket : pin->input_sockets())
                frame.externalInputs.push_back(socket);

            for (auto* socket : pin->output_sockets())
                frame.externalOutputs.push_back(socket);
        }
    }

    if (frame.layout == FrameNodeLayout::NoLayout)
        return;

    const bool freeChildren = frame.layout == FrameNodeLayout::ChildCanvas;
    auto* sofaNode = m_node->getSofaObject();

    unsigned freeIndex = 0;

    for (auto& object : sofaNode->object) {
        if (!object || object->getClassName() == "RequiredPlugin")
            continue;

        auto* objectGui = getGuiObject(object.get());
        if (!objectGui)
            continue;

        if (freeChildren && !objectGui->hasInitializedPosition()) {
            objectGui->setPosition(
                30 + (freeIndex % 2) * 260,
                30 + (freeIndex / 2) * 140);
        }
        ++freeIndex;

        const FrameNodeLayout childLayout =
            freeChildren ? objectGui->getLayout()
                         : FrameNodeLayout::TreeLeaf;

        FrameNode& child = frame.addChild(childLayout, objectGui);

        // addChild() already calls childGui->buildFrame() and then applies the
        // presentation layout. Do not call buildFrame() a second time here.
        child.layout = childLayout;
        child.contextCanvas = childLayout == FrameNodeLayout::ChildCanvas;
    }

    for (auto& childNode : sofaNode->child) {
        if (!childNode)
            continue;

        auto* childGui = getGuiNode(childNode.get());
        if (!childGui)
            continue;

        if (freeChildren && !childGui->hasInitializedPosition()) {
            childGui->setPosition(
                30 + (freeIndex % 2) * 260,
                30 + (freeIndex / 2) * 140);
        }
        ++freeIndex;

        const FrameNodeLayout childLayout =
            freeChildren ? childGui->getLayout()
                         : FrameNodeLayout::TreeBranch;

        // In a ChildCanvas the actual SofaNodeRefGui owns interaction.
        // In the attached tree presentation only, use the inert placeholder so
        // an individual tree row cannot be dragged/resized independently.
        NodeActionGui* childAction =
            freeChildren
                ? static_cast<NodeActionGui*>(childGui)
                : static_cast<NodeActionGui*>(&childGui->m_in_tree);

        FrameNode* child = nullptr;

        for (FrameNode* existing : frame.children) {
            if (existing && existing->gui == childGui) {
                child = existing;
                break;
            }
        }

        if (!child) {
            child = &frame.addChild(childLayout, childGui, childAction);
        } else {
            // If this GUI record was already materialized, only apply the
            // presentation role selected by this parent.
            child->layout = childLayout;
            child->contextCanvas = childLayout == FrameNodeLayout::ChildCanvas;
            child->actionGui = childAction;
        }

        // IMPORTANT: never force child->expanded here.
        // bindNodeCapabilities() has already copied the persistent
        // ExpandableNodeGui state into the transient FrameNode. Overwriting it
        // here is what made ChildCanvas SOFA nodes appear permanently expanded.
    }
}

} // namespace assist::visual
