#include <assist/sofa/SofaObjectRefGui.h>
#include <string_view>

namespace assist::visual {

void SofaObjectRefGui::buildFrame(FrameNode& frame) const {
    if (frame.configured) return;
    frame.configured = true;
    frame.gui = const_cast<SofaObjectRefGui*>(this);
    frame.actionGui = const_cast<SofaObjectRefGui*>(this);
    frame.frameId = m_ID;
    frame.title = m_node->getName();
    frame.subtitle = m_node->getClassName();
    // SOFA scene-graph rows never use the hover-only minimalist rendering:
    // exported proxy names must remain readable on their owning component.
    frame.sofaPresentation = true;
    auto* self = const_cast<SofaObjectRefGui*>(this);
    frame.resolveColor = [self](BaseNodeViewer* view) { return self->getColor(view); };
    frame.translatePersistent = [self](Vec2d offset) { self->translate(offset); };
    frame.restrictSignalSources = true;
    frame.includeForcedSignalSources = true;

    frame.addPin(m_node->getDataInterface(), false, true);
    for (auto* value : m_node->getParams()) frame.addPin(value);
    for (auto* value : m_node->getDataFields()) frame.addPin(sofaplugin::toAssistData(value));

    // Native SOFA BaseLink objects are not ASSIST BaseConnectables. In Graph
    // view, represent them through the stable interface pins of their owner
    // and target wrappers. This keeps the SOFA model untouched while making
    // relations such as Mapping.input/output and force-field state links
    // visible in exactly the same focused graph as Data parent links.
    if (frame.graph) {
        for (auto* link : m_node->getLinks()) {
            if (!link || link->isDuplicate()) continue;
            // `context` is SOFA's structural ownership relation between an
            // object and its scene node.  The scene tree already represents
            // it; drawing it again as a dependency edge obscures the actual
            // component links in the focused graph.
            if (std::string_view(link->getName()) == "context") continue;
            for (std::size_t i = 0; i < link->getSize(); ++i) {
                auto* linked = link->getLinkedBase(i);
                auto* targetObject = dynamic_cast<sofa::core::objectmodel::BaseObject*>(linked);
                auto* target = targetObject ? sofaplugin::toAssistObject(targetObject) : nullptr;
                core::InternalDataOwner* targetEndpoint =
                    target && target != m_node ? target->getDataInterface() : nullptr;
                if (!targetEndpoint) {
                    auto* targetNode = dynamic_cast<sofa::simulation::Node*>(linked);
                    if (auto* wrapper = targetNode ? sofaplugin::toAssistNode(targetNode) : nullptr) {
                        // SOFA nodes expose their stable accessor as their
                        // graph-level interface endpoint.
                        for (auto* value : wrapper->getConnectable()) {
                            if (value && std::string_view(value->getName()) == "accessor") {
                                targetEndpoint = value;
                                break;
                            }
                        }
                    }
                }
                if (!targetEndpoint) continue;
                frame.graph->registerPresentationLink(
                    link, i, m_node->getDataInterface(), targetEndpoint);
            }
        }
    }
    if (auto* links = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
        for (auto* value : links->getLinks()) frame.addPin(value);
        for (auto* value : links->getDataIn()) frame.addPin(value);
        for (auto* value : links->getDataOut()) frame.addPin(value);
    }
    if (auto* tasks = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto* task : tasks->getTasks()) {
            frame.addPin(task);
            for (auto* input : task->get_inputs())
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    frame.addPin(owner, false);
            for (auto* output : task->getOutputSignals()) frame.addPin(output, false);
        }
    }
    // All resolved frame records are finalized once, after construction, by
    // EditorFrameGraph::build(). No provisional sort is needed here.
}

} // namespace assist::visual
