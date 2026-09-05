#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::visual {

class SofaRootFrameRenderer final : public FrameNodeRenderer {
public:
    SofaRootFrameRenderer(SofaRootNodeGui* state, const FrameNode& frame)
        : m_state(state), m_pins(frame.directPins) {
        std::unordered_set<NodePinGui*> capturedPins;
        for (FramePin* pin : m_pins)
            if (pin && pin->gui) capturedPins.insert(pin->gui);
        for (auto* connectable : state->m_node->getConnectable()) {
            NodePinGui* gui = NodeEditor::toPinGui(connectable);
            if (!gui || !capturedPins.insert(gui).second) continue;
            auto pin = std::make_unique<FramePin>();
            pin->model = connectable;
            pin->gui = gui;
            pin->externalGui = dynamic_cast<BaseExternalNodePin*>(gui);
            pin->domain = GraphDomain::Data | GraphDomain::Task;
            gui->buildFrame(*pin);
            m_pins.push_back(pin.get());
            m_pinStorage.push_back(std::move(pin));
        }
        std::unordered_set<core::BaseConnectable*> external;
        state->find_external(state->m_node, external);
        for (auto* value : external) {
            if (auto* pin = NodeEditor::toPinGui(value)) {
                for (auto* socket : pin->input_sockets()) m_externalInputs.push_back(socket);
                for (auto* socket : pin->output_sockets()) m_externalOutputs.push_back(socket);
            }
        }
        captureObjects(state->m_node->getSofaObject());
        for (auto& child : state->m_node->getSofaObject()->child) {
            if (!child) continue;
            if (auto* gui = state->getGuiNode(child.get()))
                m_nodes.emplace(gui, std::make_unique<SofaNodeFrameNode>(gui));
        }
    }

    void draw(const FrameNode&, BaseNodeViewer* view) override {
        auto* state = m_state;
        auto* model = state ? state->m_node : nullptr;
        if (!model || !NodeEditor::registerNodeId(state->getId(), "SofaRootFrameRenderer")) return;

        const Vec2d position = state->p_position.getValue();
        const double width = state->p_size.getValue()[0];
        const Vec4f color(1.0, 0.3, 0.0, 0.9);
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);
        ed::BeginNode(state->getId());
        ed::SetNodePosition(state->getId(), ImVec2(position[0], position[1]));
        const ImVec2 origin = ImGui::GetCursorPos();
        state->m_header_size[0] = FrameNode::drawHeaderText(width, model->getName(), "SofaRoot", state);
        state->m_header_size[0] = std::max(drawPins(view, width), state->m_header_size[0]);
        state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y;
        ImGui::Dummy(ImVec2(width - size_padding_x(), 0));
        ed::EndNode();
        ImGui::PopStyleVar();
        ed::PopStyleColor();

        if (state->isExpanded()) {
            const float y = ImGui::GetCursorPosY();
            const float childWidth = drawTree(model, view);
            drawTreeOutline(childWidth, ImGui::GetCursorPosY() - y);
            state->p_size.setValue({
                std::max(state->m_header_size[0], static_cast<double>(childWidth)) + size_padding_x(),
                ImGui::GetCursorPosY() - origin.y + size_padding_y()});
        } else {
            state->p_size.setValue({state->m_header_size[0] + size_padding_x(),
                                    state->m_header_size[1] + size_padding_y()});
        }
        drawDetached(model, view);
        const ImVec2 absolute = ed::GetNodePosition(state->getId());
        state->m_absolute_position = Vec2d(absolute.x, absolute.y);
    }

private:
    double drawPins(BaseNodeViewer* view, double width) {
        double result = FramePin::drawList(view, m_pins, width);
        if (!m_state->isExpanded())
            result = std::max(result, static_cast<double>(drawExternalPins(view, width)));
        return result;
    }

    float drawExternalPins(BaseNodeViewer* view, double width) {
        double inputWidth = 0, outputWidth = 0;
        const float x = ImGui::GetCursorPosX(), y = ImGui::GetCursorPosY();
        for (BaseSocket* socket : m_externalInputs) {
            if (!socket->isForcedVisible()) continue;
            const double nameWidth = ImGui::CalcTextSize(socket->getName()).x;
            FramePin::drawSocket(view, socket);
            ImGui::SameLine(); ImGui::Text("%s", socket->getName());
            inputWidth = std::max(inputWidth, nameWidth + PIN_ICON_SIZE);
        }
        ImGui::SetCursorPosY(y);
        for (BaseSocket* socket : m_externalOutputs) {
            if (!socket->isForcedVisible()) continue;
            const ImVec2 nameSize = ImGui::CalcTextSize(socket->getName());
            const float pinY = ImGui::GetCursorPosY();
            ImGui::SetCursorPosY(pinY + (PIN_ICON_SIZE - nameSize.y) * 0.5f);
            ImGui::SetCursorPosX(x + width - nameSize.x - PIN_ICON_SIZE - size_padding_x());
            ImGui::Text("%s", socket->getName());
            ImGui::SetCursorPosX(x + width - PIN_ICON_SIZE - size_padding_x());
            ImGui::SetCursorPosY(pinY);
            FramePin::drawSocket(view, socket);
            outputWidth = std::max(outputWidth, static_cast<double>(nameSize.x + PIN_ICON_SIZE));
        }
        ImGui::Dummy(ImVec2(0, 0));
        return inputWidth + outputWidth;
    }

    void drawTreeOutline(float width, float height) {
        const Vec2d position = m_state->p_position.getValue();
        const ImVec2 begin(position[0], position[1] + ed::GetNodeSize(m_state->getId()).y);
        const ImVec2 size(width + 15, height + 5);
        ImGui::GetWindowDrawList()->AddRect(begin, begin + size, ImColor(200, 200, 200, 200),
                                            ed::GetStyle().NodeRounding, 3.0, 0);
    }

    float drawTree(sofaplugin::SofaRoot* model, BaseNodeViewer* view) {
        const Vec2d position = m_state->p_position.getValue();
        const double width = m_state->p_size.getValue()[0];
        double result = width - size_padding_x();
        const float x = position[0];
        float y = position[1] + ed::GetNodeSize(m_state->getId()).y + 5;
        const float z = ed::GetNodeZPosition(m_state->getId());
        auto* root = model->getSofaObject();
        for (auto& object : root->object) {
            if (!object || object->getClassName() == "RequiredPlugin") continue;
            auto* gui = m_state->getGuiObject(object.get());
            if (!gui) continue;
            auto found = m_objects.find(gui);
            if (found == m_objects.end()) continue;
            const Vec2d size = found->second->draw(view, x, y, width - size_padding_x(), 0);
            ed::SetNodeZPosition(gui->getId(), z + 1);
            result = std::max(result, size[0]);
            y += size[1] + 2;
        }
        for (auto& child : root->child) {
            if (!child) continue;
            auto* gui = m_state->getGuiNode(child.get());
            if (!gui) continue;
            ed::SetNodeZPosition(gui->getId(), z + 1);
            auto found = m_nodes.find(gui);
            if (found == m_nodes.end()) continue;
            const Vec2d size = found->second->drawInTree(view, x, y, width - size_padding_x(), 0);
            result = std::max(result, size[0]);
            y += size[1] + 2;
        }
        return result;
    }

    void drawDetached(sofaplugin::SofaRoot* model, BaseNodeViewer* view) {
        for (auto& child : model->getSofaObject()->child) {
            if (!child) continue;
            if (auto* gui = m_state->getGuiNode(child.get())) {
                auto found = m_nodes.find(gui);
                if (found != m_nodes.end()) found->second->drawDetached(view);
            }
        }
    }

    void captureObjects(sofa::simulation::Node* node) {
        if (!node) return;
        for (auto& object : node->object) {
            if (!object || object->getClassName() == "RequiredPlugin") continue;
            if (auto* gui = m_state->getGuiObject(object.get()))
                m_objects.emplace(gui, std::make_unique<SofaObjectFrameNode>(gui));
        }
    }

    SofaRootNodeGui* m_state;
    std::vector<std::unique_ptr<FramePin>> m_pinStorage;
    std::vector<FramePin*> m_pins;
    std::vector<BaseSocket*> m_externalInputs;
    std::vector<BaseSocket*> m_externalOutputs;
    std::unordered_map<SofaObjectRefGui*, std::unique_ptr<SofaObjectFrameNode>> m_objects;
    std::unordered_map<SofaNodeRefGui*, std::unique_ptr<SofaNodeFrameNode>> m_nodes;
};

void SofaRootNodeGui::buildFrame(FrameNode& frame) const {
    frame.renderer = std::make_shared<SofaRootFrameRenderer>(const_cast<SofaRootNodeGui*>(this), frame);
}

    static BaseNodeGui * create_sofa_root(sofaplugin::SofaRoot * root) {
        return new SofaRootNodeGui(root);
    }

    static NodePinGui * create_sofa_wrapper(sofaplugin::AssistSofaParamsWrapper * sofa) {
        auto res = new SofaWrapperGui(sofa);
        res->setVisible(false);
        return res;
    }

    static BaseNodeGui * create_sofa_context(sofaplugin::AssistSofaContext * root) {
        return new SofaNodeRefGui(root);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        NodeGuiFactory::add<sofaplugin::AssistSofaContext>(&create_sofa_context);        
        NodeGuiFactory::add<sofaplugin::SofaRoot>(&create_sofa_root);
        PinFactory::add<sofaplugin::AssistSofaParamsWrapper>(&create_sofa_wrapper);
    }

}
