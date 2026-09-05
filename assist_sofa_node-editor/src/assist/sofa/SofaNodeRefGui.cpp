#include <assist/sofa/SofaNodeRefGui.h>

namespace assist::visual {

struct SofaNodeFrameNode::Impl {
    SofaNodeRefGui* state = nullptr;
    std::vector<std::unique_ptr<FramePin>> pinStorage;
    std::vector<FramePin*> pins;
    std::vector<BaseSocket*> externalInputs;
    std::vector<BaseSocket*> externalOutputs;
    std::vector<std::unique_ptr<SofaObjectFrameNode>> objects;
    std::vector<std::unique_ptr<SofaNodeFrameNode>> children;

    explicit Impl(SofaNodeRefGui* value) : state(value) {
        std::unordered_set<NodePinGui*> seen;
        auto addPin = [&](core::InternalDataOwner* owner, bool direct = true) {
            if (!owner) return;
            NodePinGui* gui = NodeEditor::toPinGui(owner);
            if (!gui || !seen.insert(gui).second) return;
            auto frame = std::make_unique<FramePin>();
            frame->model = owner;
            frame->gui = gui;
            frame->externalGui = dynamic_cast<BaseExternalNodePin*>(gui);
            frame->domain = GraphDomain::Data | GraphDomain::Task;
            if (direct) pins.push_back(frame.get());
            pinStorage.push_back(std::move(frame));
        };
        for (auto* value : state->m_node->getConnectable()) addPin(value);
        if (auto* tasks = dynamic_cast<core::TaskContainer*>(state->m_node))
            for (auto* value : tasks->getTasks()) {
                addPin(value);
                for (auto* input : value->get_inputs())
                    if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input)) addPin(owner, false);
                for (auto* output : value->getOutputSignals()) addPin(output, false);
            }
        std::unordered_map<core::InternalDataOwner*, FramePin*> byOwner;
        for (auto& frame : pinStorage) {
            frame->gui->buildFrame(*frame);
            byOwner.emplace(frame->model, frame.get());
        }
        for (auto& frame : pinStorage) {
            if (!frame->task) continue;
            for (auto* input : frame->task->get_inputs())
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    if (auto found = byOwner.find(owner); found != byOwner.end()) frame->taskInputs.push_back(found->second);
            for (auto* output : frame->task->getOutputSignals())
                if (auto found = byOwner.find(output); found != byOwner.end()) frame->taskOutputs.push_back(found->second);
        }

        std::unordered_set<core::BaseConnectable*> external;
        state->find_external(state->m_node, external);
        for (auto* value : external) {
            if (auto* pin = NodeEditor::toPinGui(value)) {
                for (auto* socket : pin->input_sockets()) externalInputs.push_back(socket);
                for (auto* socket : pin->output_sockets()) externalOutputs.push_back(socket);
            }
        }

        auto* sofaNode = state->m_node->getSofaObject();
        for (auto& object : sofaNode->object) {
            if (!object || object->getClassName() == "RequiredPlugin") continue;
            if (auto* gui = state->getGuiObject(object))
                objects.push_back(std::make_unique<SofaObjectFrameNode>(gui));
        }
        for (auto& child : sofaNode->child) {
            if (!child) continue;
            if (auto* gui = state->getGuiNode(child))
                children.push_back(std::make_unique<SofaNodeFrameNode>(gui));
        }
    }

    double drawExternalPins(BaseNodeViewer* view, double width) {
        double inputWidth = 0, outputWidth = 0;
        const float x = ImGui::GetCursorPosX(), y = ImGui::GetCursorPosY();
        for (BaseSocket* socket : externalInputs) {
            if (!socket->isForcedVisible()) continue;
            const double textWidth = ImGui::CalcTextSize(socket->getName()).x;
            FramePin::drawSocket(view, socket);
            ImGui::SameLine(); ImGui::Text("%s", socket->getName());
            inputWidth = std::max(inputWidth, textWidth + PIN_ICON_SIZE);
        }
        ImGui::SetCursorPosY(y);
        for (BaseSocket* socket : externalOutputs) {
            if (!socket->isForcedVisible()) continue;
            const ImVec2 text = ImGui::CalcTextSize(socket->getName());
            const float pinY = ImGui::GetCursorPosY();
            ImGui::SetCursorPosY(pinY + (PIN_ICON_SIZE - text.y) * 0.5f);
            ImGui::SetCursorPosX(x + width - text.x - PIN_ICON_SIZE - size_padding_x());
            ImGui::Text("%s", socket->getName());
            ImGui::SetCursorPosX(x + width - PIN_ICON_SIZE - size_padding_x());
            ImGui::SetCursorPosY(pinY);
            FramePin::drawSocket(view, socket);
            outputWidth = std::max(outputWidth, static_cast<double>(text.x + PIN_ICON_SIZE));
        }
        ImGui::Dummy(ImVec2(0, 0));
        return inputWidth + outputWidth;
    }

    double drawPins(BaseNodeViewer* view, double width) {
        double result = FramePin::drawList(view, pins, width);
        if (!state->isExpanded()) result = std::max(result, drawExternalPins(view, width));
        return result;
    }

    Vec2d drawPlaceholder(double x, double y, double width) {
        const ed::NodeId id = state->m_in_tree.getId();
        if (!NodeEditor::registerNodeId(id, "SofaNodeFrameNode::placeholder")) return {};
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(0.6, 0.1, 0.0, 0.9));
        ed::BeginNode(id);
        ed::SetNodePosition(id, ImVec2(x, y));
        ImGui::Dummy(ImVec2(width, 0));
        const std::string name = state->getName();
        const float origin = ImGui::GetCursorPosX();
        ImGui::SetCursorPosX(origin + (width - ImGui::CalcTextSize(name.c_str()).x) * 0.5f);
        ImGui::TextUnformatted(name.c_str());
        ImGui::SetCursorPosX(origin + (width - 70) * 0.5f);
        ImGui::TextUnformatted("[DETACHED]");
        ed::EndNode();
        ed::PopStyleColor();
        const ImVec2 absolute = ed::GetNodePosition(id);
        state->m_absolute_position = Vec2d(absolute.x, absolute.y);
        return Vec2d(width, ed::GetNodeSize(id).y);
    }

    Vec2d drawAttached(BaseNodeViewer* view, double x, double y, double width, double indent) {
        if (!NodeEditor::registerNodeId(state->m_ID, "SofaNodeFrameNode::attached")) return {};
        const double nodeWidth = width - indent;
        const Vec4f color(1.0, 0.3, 0.0, 0.9);
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0f);
        ed::BeginNode(state->m_ID);
        ed::SetNodePosition(state->m_ID, ImVec2(x + indent, y));
        double resultWidth = std::max(nodeWidth,
            static_cast<double>(FrameNode::drawHeaderText(nodeWidth, state->getName(), nullptr, state)));
        resultWidth = std::max(resultWidth, drawPins(view, nodeWidth + size_padding_x()));
        ImGui::Dummy(ImVec2(nodeWidth, 0));
        ed::EndNode();
        ImGui::PopStyleVar();
        ed::PopStyleColor();

        const float nodeHeight = ed::GetNodeSize(state->m_ID).y;
        float bottom = y;
        if (state->isExpanded()) {
            const float z = ed::GetNodeZPosition(state->m_ID);
            for (auto& object : objects) {
                const Vec2d size = object->draw(view, x, bottom + nodeHeight, width, indent + 15);
                resultWidth = std::max(resultWidth, size[0]);
                bottom += size[1] + 2;
            }
            for (auto& child : children) {
                const Vec2d size = child->drawInTree(view, x, bottom + nodeHeight, nodeWidth, indent + 15);
                resultWidth = std::max(resultWidth, size[0]);
                bottom += size[1] + 2;
            }
            ImGui::GetWindowDrawList()->AddLine(ImVec2(x + indent + 5, y + nodeHeight),
                ImVec2(x + indent + 5, nodeHeight + bottom - 5), ImColor(200, 200, 200, 255), 5.0f);
            ed::SetNodeZPosition(state->m_ID, z);
        }
        const double subtreeHeight = nodeHeight + bottom - y;
        state->p_size.setValue({nodeWidth, subtreeHeight});
        const ImVec2 absolute = ed::GetNodePosition(state->m_ID);
        state->m_absolute_position = Vec2d(absolute.x, absolute.y);
        return Vec2d(resultWidth, subtreeHeight);
    }

    void drawStandalone(BaseNodeViewer* view) {
        const Vec2d position = state->p_position.getValue();
        const double width = state->p_size.getValue()[0];
        const Vec2d size = drawAttached(view, position[0], position[1], width, 0);
        state->m_header_size = size;
    }
};

SofaNodeFrameNode::SofaNodeFrameNode(SofaNodeRefGui* state)
    : m_impl(std::make_unique<Impl>(state)) {}
SofaNodeFrameNode::~SofaNodeFrameNode() = default;
SofaNodeFrameNode::SofaNodeFrameNode(SofaNodeFrameNode&&) noexcept = default;
SofaNodeFrameNode& SofaNodeFrameNode::operator=(SofaNodeFrameNode&&) noexcept = default;

Vec2d SofaNodeFrameNode::drawInTree(BaseNodeViewer* view, double x, double y, double width, double indent) {
    if (m_impl->state->m_node->isDetached()) return m_impl->drawPlaceholder(x, y, width - indent);
    return m_impl->drawAttached(view, x, y, width, indent);
}

void SofaNodeFrameNode::drawDetached(BaseNodeViewer* view) {
    if (m_impl->state->m_node->isDetached()) m_impl->drawStandalone(view);
    for (auto& child : m_impl->children) child->drawDetached(view);
}

} // namespace assist::visual
