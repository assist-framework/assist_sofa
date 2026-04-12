#pragma once

#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::visual {

class AssistSofaContextGui : public ContextNodeGui {
public:

    typedef std::shared_ptr<AssistSofaContextGui> SPtr;

    AssistSofaContextGui(sofaplugin::AssistSofaContext * node)
    : ContextNodeGui(node)
    , m_sofa(node)
    {
        // visual::BlockPositionFactory::invoke(m_sofa);
    }

    Vec4f getColor(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void drawTreeMenu(NodeView * fw) override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * /*fw*/) override { return NULL; }

    ContextNodeGui * can_group(ax::NodeEditor::NodeId,  NodeView *) override { return nullptr; }

private:
    sofaplugin::AssistSofaContext * m_sofa;

};

}

