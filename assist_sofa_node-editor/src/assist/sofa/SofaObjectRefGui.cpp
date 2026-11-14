#include <assist/sofa/SofaObjectRefGui.h>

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
