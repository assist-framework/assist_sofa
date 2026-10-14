#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaFrameExternalPins.h>

namespace assist::visual {

void SofaNodeRefGui::buildFrame(FrameNode& frame) const {
    // Keep this guard for compatibility with legacy callers that may still call
    // buildFrame() explicitly after FrameNode::addChild(). FrameGraph/addChild()
    // remain responsible for the actual frame lifecycle.
    if (frame.configured) return;
    sofa_frame_external::BuildScope externalPinsScope;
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

    // The graph performs one global finalizePins() after every pin is configured.
    // Keep the cache-owned set as a view; avoid rehashing every descendant
    // into a second set during every active editor frame.
    // An expanded SOFA branch exposes its descendants through their own
    // FrameNodes/FramePins. Its aggregate external-socket list is never drawn,
    // and re-registering every descendant owner here duplicates the work of
    // the child materialization pass. Collapsed branches still require their
    // external pins; TaskFlow keeps its synthetic source list; NoLayout can
    // suppress descendants, so conservatively preserve its boundary records.
    const bool requiresAggregateBoundary =
        NodeEditor::getActiveProjection() == GraphProjection::TaskFlow ||
        frame.layout == FrameNodeLayout::NoLayout ||
        (!isExpanded() && !frame.forceChildren);
    if (requiresAggregateBoundary) {
        const auto& external = sofa_frame_external::external_view(m_node);
        frame.externalInputs.reserve(frame.externalInputs.size() + external.size());
        frame.externalOutputs.reserve(frame.externalOutputs.size() + external.size());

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
    }
    // Collapsed aggregates keep their external pins; expanded ones expose the
    // same descendants individually, without a second parent aggregation.
    // Only the expanded/visible GUI structure needs child FrameNode records.
    // Force children for the context opened in its own editor canvas.
    const bool collapsedSubtree =
        !frame.forceChildren && !isExpanded() &&
        NodeEditor::getActiveProjection() != GraphProjection::TaskFlow;
    if (collapsedSubtree)
        frame.childrenPruned = true;
    if (frame.layout == FrameNodeLayout::NoLayout || collapsedSubtree)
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
