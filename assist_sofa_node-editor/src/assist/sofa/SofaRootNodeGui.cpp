#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/BaseNodeViewer.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/sofa/SofaFrameExternalPins.h>
#include <assist/sofaplugin/AssistSofaContext.h>
#include <assist/core/model/links/ProxyLink.h>
#include <unordered_set>
#include <algorithm>
#include <utility>

namespace assist::visual {

Vec4f SofaRootNodeGui::getColor(BaseNodeViewer* /*view*/) {
    // SofaRoot is a BlockNode: keep explicit tag colors like BlockNodeGui.
    // Its own default is the historic SOFA orange, not ASSIST group green.
    if (!getTag().empty()) {
        auto editor = core::RootContext::getRootContext()
                          ->internalData().get_or_create<NodeEditor>();
        const auto it = editor->getTagColors().find(getTag());
        if (it != editor->getTagColors().end()) return it->second;
    }
    return Vec4f(1.0f, 0.3f, 0.0f, 0.9f);
}

void SofaRootNodeGui::buildFrame(FrameNode& frame) const {
    if (frame.configured) return;
    sofa_frame_external::BuildScope externalPinsScope;
    ContextNodeGui::buildFrame(frame);
    // Only root-owned SOFA data belong on this row. Child data can also
    // appear in BlockNode::getConnectable() through a proxy; rendering that
    // child pin here would submit its editor PinId a second time.
    for (auto* connectable : m_node->getConnectable()) {
        if (auto* sofa = dynamic_cast<sofaplugin::AssistSofaParamsWrapper*>(connectable))
            if (sofa->getConnectableOwner() == m_node)
                frame.addPin(sofa);
    }
    auto* self = const_cast<SofaRootNodeGui*>(this);
    frame.configured = true;
    frame.layout = getLayout();
    frame.sofaPresentation = true;
    frame.contextCanvas = frame.layout == FrameNodeLayout::ChildCanvas;
    frame.title = m_node->getName();
    frame.expandable = true;
    frame.expanded = isExpanded();
    frame.setExpanded = [self](bool expanded) {
        if (expanded) self->expand(); else self->shrink();
    };
    frame.restrictSignalSources = !frame.forceChildren;
    frame.includeForcedSignalSources = true;
    frame.taskProjectionShowsChildren = frame.forceChildren;

    // The expanded root renders external pins on its children; aggregating
    // every child's data again on the root duplicates tens of thousands of
    // socket traversals. Preserve the aggregate when folded or in TaskFlow,
    // and if descendants will not be materialized for this layout.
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
    // Include the SOFA data pins added after the generic context frame.
    frame.finalizePins();
    // Collapsed SOFA aggregates display public proxy rows only, never raw
    // sockets from their descendants. Retain nonvisual pin records for links,
    // but do not materialize thousands of invisible child presentation rows.
    // The opened context is exceptional: its children are the editor roots.
    const bool focusedDescendant = frame.graph && frame.graph->focusedGui();
    const bool collapsedSubtree =
        !frame.forceChildren && !focusedDescendant && !isExpanded() &&
        NodeEditor::getActiveProjection() != GraphProjection::TaskFlow;
    if (collapsedSubtree)
        frame.childrenPruned = true;
    if (frame.layout == FrameNodeLayout::NoLayout || collapsedSubtree)
        return;
    // An opened context owns a standalone graph canvas, even if its stored
    // presentation in the enclosing view is a tree preview.
    const bool freeChildren = frame.forceChildren || focusedDescendant ||
        frame.layout == FrameNodeLayout::ChildCanvas;
    auto* root = m_node->getSofaObject();
    unsigned freeIndex = 0;
    for (auto& object : root->object) {
        if (!object || object->getClassName() == "RequiredPlugin") continue;
        if (auto* objectGui = const_cast<SofaRootNodeGui*>(this)->getGuiObject(object.get())) {
            if (freeChildren && !objectGui->hasInitializedPosition())
                objectGui->setPosition(30 + (freeIndex % 2) * 260, 30 + (freeIndex / 2) * 140);
            ++freeIndex;
            frame.addChild(freeChildren ? objectGui->getLayout() : FrameNodeLayout::TreeLeaf, objectGui);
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
            // A SOFA Node behaves like a child GroupNode in an opened
            // graph: a compact ChildCanvas container (expand to see its
            // descendants), not a second TreeRoot competing for the canvas.
            // This changes only the transient presentation, never saved GUI
            // layout or SOFA model ownership.
            const FrameNodeLayout childLayout =
                freeChildren ? FrameNodeLayout::ChildCanvas
                             : FrameNodeLayout::TreeBranch;
            NodeActionGui* childAction =
                freeChildren ? static_cast<NodeActionGui*>(childGui)
                             : childGui->attachedTreeAction();
            if (!child) child = &frame.addChild(childLayout, childGui, childAction);
            else {
                child->layout = childLayout;
                child->contextCanvas = childLayout == FrameNodeLayout::ChildCanvas;
                child->actionGui = childAction;
            }
        }
    }

    // Resolve exported pins to the deepest visible SofaNode that encloses
    // their SOFA target. A folded SofaNode is still visible and becomes the
    // public endpoint; an invisible descendant uses its nearest visible
    // ancestor instead. The underlying BlockNode exports remain unchanged.
    if (frame.expanded &&
        NodeEditor::getActiveProjection() != GraphProjection::TaskFlow) {
        auto resolveTarget = [](core::BaseConnectable* value) {
            std::unordered_set<core::BaseConnectable*> visited;
            while (auto* proxy = dynamic_cast<core::BaseProxy*>(value)) {
                if (!visited.insert(value).second) return static_cast<core::BaseConnectable*>(nullptr);
                value = proxy->getConnectable();
            }
            return value;
        };
        auto contains = [](sofaplugin::AssistSofaNodeWrapper* wrapper,
                           core::BaseConnectable* value) {
            if (!wrapper || !value) return false;
            // Use model ownership only. external_view() also contains values
            // merely connected across sibling SOFA nodes; using it here made
            // the first connected sibling steal the proxy and could even draw
            // an output (Mechanical.position -> Visual) as an input after the
            // subtree was detached.
            return wrapper->isChild(value->getConnectableOwner());
        };
        // Result {found, visible host}. The host is always the deepest
        // visible row which contains the target: the component itself when
        // it is materialized, otherwise its nearest visible/folded SofaNode.
        // Keeping an explicit owner even when the real pin is visible is
        // important: the public proxy must move down from SofaRoot instead of
        // being drawn a second time beside the component pin.
        auto findHost = [&](auto&& self, FrameNode* parent, FrameNode* lastVisible,
                            core::BaseConnectable* target)
                            -> std::pair<bool, FrameNode*> {
            for (FrameNode* child : parent->children) {
                if (!child || !child->gui) continue;
                if (auto* sofaGui = dynamic_cast<SofaNodeRefGui*>(child->gui)) {
                    auto* wrapper = sofaplugin::toAssistNode(sofaGui->getSofaNode());
                    if (!contains(wrapper, target)) continue;
                    if (child->detached) return {true, child};
                    if (!child->gui->p_visible.getValue())
                        return {true, lastVisible};
                    if (child->childrenPruned ||
                        !child->childrenVisible(NodeEditor::getActiveProjection()) ||
                        child->layout == FrameNodeLayout::NoLayout)
                        return {true, child};
                    auto deeper = self(self, child, child, target);
                    return deeper.first ? deeper : std::pair<bool, FrameNode*>{true, child};
                }
                if (auto* objectGui = dynamic_cast<SofaObjectRefGui*>(child->gui)) {
                    auto* wrapper = objectGui->getNode();
                    if (!wrapper) continue;
                    bool owns = false;
                    for (auto* owned : wrapper->getConnectable()) {
                        if (owned == target) { owns = true; break; }
                    }
                    if (owns)
                        return {true, child->gui->p_visible.getValue() ? child : lastVisible};
                }
            }
            return {false, nullptr};
        };

        // The root keeps only exports which could not be assigned to a
        // visible descendant. Promoted exports must not also be submitted on
        // the root, or imgui-node-editor sees duplicate PinIds.
        frame.filterSofaGraphBoundary = true;
        auto place = [&](const std::vector<FramePin*>& pins, bool input,
                         std::vector<FramePin*>& rootGraphPins) {
            for (FramePin* pin : pins) {
                if (!pin || !pin->model) continue;
                auto* proxy = dynamic_cast<core::BaseProxy*>(pin->model);
                core::BaseConnectable* target = proxy
                    ? resolveTarget(proxy->getConnectable()) : nullptr;
                if (!target) {
                    rootGraphPins.push_back(pin);
                    continue;
                }
                auto [found, host] = findHost(findHost, &frame, &frame, target);
                if (!found || !host) {
                    rootGraphPins.push_back(pin);
                    continue;
                }
                // The root itself is the fallback only if the first SOFA
                // ancestor is not visible. No fake SOFA child is created.
                if (host == &frame) {
                    rootGraphPins.push_back(pin);
                } else {
                    auto& shown = input ? host->contextInputs : host->contextOutputs;
                    if (std::find(shown.begin(), shown.end(), pin) == shown.end())
                        shown.push_back(pin);
                    auto& hidden = input ? host->hiddenSofaInputProxies
                                         : host->hiddenSofaOutputProxies;
                    if (std::find(hidden.begin(), hidden.end(), pin) == hidden.end())
                        hidden.push_back(pin);
                    // A folded SOFA branch might also expose the hidden
                    // original as a raw data row. The explicit public proxy
                    // replaces that row, but its frame/pin record is retained
                    // for link discovery and endpoint ownership.
                    host->directPins.erase(std::remove_if(
                        host->directPins.begin(), host->directPins.end(),
                        [target](FramePin* raw) {
                            return raw && raw->model == target;
                        }), host->directPins.end());
                }
                // Keep SofaRoot's already-working original link route. Only
                // promoted child SofaNodes need the extra visual alias; the
                // root boundary is already handled by normal model proxies.
                if (target && frame.graph && host != &frame)
                    frame.graph->registerSofaVisualProxy(target, pin, host);
            }
        };
        place(frame.contextInputs, true, frame.sofaGraphInputProxies);
        place(frame.contextOutputs, false, frame.sofaGraphOutputProxies);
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
