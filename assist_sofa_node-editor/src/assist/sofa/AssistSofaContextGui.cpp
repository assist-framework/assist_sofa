#include <assist/sofa/AssistSofaContextGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/BlockPositionFactory.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

void AssistSofaContextGui::drawTreeMenu(NodeView * ) {
    if(!m_sofa) return;
    TreeViewFactory::invoke(m_sofa);
}

void AssistSofaContextGui::deleteNode() {
    m_sofa->setContainerContext(NULL);
}

void AssistSofaContextGui::menuAction(NodeView * /*fw*/) {
    if(!m_sofa) return;

}


Vec4f AssistSofaContextGui::getColor(NodeView * /*fw*/) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return Vec4f(1.0,0.3,0.0,0.9);// = fw->getColor(getId());

}

}
