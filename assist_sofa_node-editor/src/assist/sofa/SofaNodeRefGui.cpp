#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaFrameExternalPins.h>
#include <assist/visual/drawing/Links.h>

namespace assist::visual {

namespace {
bool sofaSubtreeContains(sofa::simulation::Node* root, sofa::simulation::Node* target) {
    if (!root || !target) return false;
    if (root == target) return true;
    for (const auto& child : root->child)
        if (child && sofaSubtreeContains(child.get(), target)) return true;
    return false;
}
} // namespace

void SofaNodeRefGui::buildFrame(FrameNode& frame) const {
    // Keep this guard for compatibility with legacy callers that may still call
    // buildFrame() explicitly after FrameNode::addChild(). FrameGraph/addChild()
    // remain responsible for the actual frame lifecycle.
    if (frame.configured) return;
    sofa_frame_external::BuildScope externalPinsScope;
    frame.configured = true;

    auto* self = const_cast<SofaNodeRefGui*>(this);
    auto* focus = frame.graph
        ? dynamic_cast<SofaNodeRefGui*>(frame.graph->focusedGui()) : nullptr;
    const bool focusPath = focus && sofaSubtreeContains(
        m_node->getSofaObject(), focus->getSofaNode());
    // A focused descendant must be materialized even through collapsed
    // ancestor branches. Configure this *before* building child FrameNodes:
    // applying forceChildren only after build() cannot resurrect pruned nodes.
    if (focusPath) frame.forceChildren = true;

    frame.layout = getLayout();
    frame.sofaPresentation = true;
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
    // Preserve the historical SOFA orange. These nodes are not ordinary
    // ASSIST GroupNodes and must not inherit their green default color.
    frame.resolveColor = [](BaseNodeViewer*) {
        return Vec4f(1.0f, 0.3f, 0.0f, 0.9f);
    };
    frame.detached = m_node->isDetached();
    frame.restrictSignalSources = !frame.forceChildren;
    frame.includeForcedSignalSources = true;
    frame.taskProjectionShowsChildren = frame.forceChildren;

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
    // connections in the nonvisual frame index; their visible boundary uses
    // proxies. TaskFlow can collect synthetic signals when graph-visible.
    const bool requiresAggregateBoundary =
        NodeEditor::getActiveProjection() == GraphProjection::TaskFlow ||
        frame.layout == FrameNodeLayout::NoLayout ||
        (!isExpanded() && !frame.forceChildren);
    if (requiresAggregateBoundary) {
        const auto& external = sofa_frame_external::external_view(m_node);

        for (auto* value : external) {
        if (auto* owner = dynamic_cast<core::InternalDataOwner*>(value))
            if (auto* record = frame.addPin(owner, false))
                frame.signalSourcePins.push_back(record);
        }
    }
    // Collapsed aggregates retain only nonvisual descendant pin records;
    // expanded ones expose their actual descendants through individual rows.
    // Only the expanded/visible GUI structure needs child FrameNode records.
    // Force children for the context opened in its own editor canvas.
    const bool collapsedSubtree =
        !frame.forceChildren && !isExpanded() &&
        NodeEditor::getActiveProjection() != GraphProjection::TaskFlow;
    if (collapsedSubtree)
        frame.childrenPruned = true;

    // A folded SOFA Node is a public visual boundary even though it is not
    // an ASSIST BaseNodeContext. Keep a visible endpoint for every descendant
    // Data/Link that connects outside this subtree. Without this aggregation
    // the logical connection is retained but neither endpoint is drawable.
    // These are view-only aliases of the real pin, NOT new model proxies.
    if (collapsedSubtree && frame.layout != FrameNodeLayout::NoLayout) {
        const auto& descendants = sofa_frame_external::external_view(m_node);
        for (auto* value : descendants) {
            if (!value) continue;
            auto* pinGui = NodeEditor::toPinGui(value);
            if (!pinGui) continue;
            std::unordered_set<LinkGui*> links;
            pinGui->get_links(links);
            bool crossesBoundary = false;
            for (auto* link : links) {
                if (!link) continue;
                auto* source = link->getInputSocket();
                auto* destination = link->getOutputSocket();
                if (!source || !destination) continue;
                auto* sourceValue = source->getConnectable();
                auto* destinationValue = destination->getConnectable();
                if (!sourceValue || !destinationValue) continue;
                auto* sourceOwner = sourceValue->getConnectableOwner();
                auto* destinationOwner = destinationValue->getConnectableOwner();
                if (!sourceOwner || !destinationOwner) continue;
                if (m_node->isChild(sourceOwner) != m_node->isChild(destinationOwner)) {
                    crossesBoundary = true;
                    break;
                }
            }
            if (crossesBoundary) frame.addPin(value);
        }
    }
    if (frame.layout == FrameNodeLayout::NoLayout || collapsedSubtree)
        return;

    // An opened context owns a standalone graph canvas, even if its stored
    // presentation in the enclosing view is a tree preview.
    const bool freeChildren = frame.forceChildren || frame.layout == FrameNodeLayout::ChildCanvas;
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
            freeChildren ? FrameNodeLayout::ChildCanvas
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
