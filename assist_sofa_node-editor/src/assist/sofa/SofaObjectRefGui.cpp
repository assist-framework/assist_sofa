#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

struct SofaObjectFrameNode::Impl {
    SofaObjectRefGui* state = nullptr;
    std::vector<std::unique_ptr<FramePin>> storage;
    std::vector<FramePin*> pins;
    FramePin* headerPin = nullptr;

    explicit Impl(SofaObjectRefGui* value) : state(value) {
        std::unordered_set<NodePinGui*> seen;
        auto add = [&](core::InternalDataOwner* owner, bool header = false, bool direct = true) {
            if (!owner) return;
            NodePinGui* gui = NodeEditor::toPinGui(owner);
            if (!gui || !seen.insert(gui).second) return;
            auto pin = std::make_unique<FramePin>();
            pin->model = owner;
            pin->gui = gui;
            pin->externalGui = dynamic_cast<BaseExternalNodePin*>(gui);
            pin->domain = GraphDomain::Data | GraphDomain::Task;
            FramePin* raw = pin.get();
            storage.push_back(std::move(pin));
            if (header) headerPin = raw;
            else if (direct) pins.push_back(raw);
        };
        auto* model = state->m_node;
        add(model->getDataInterface(), true);
        for (auto* value : model->getParams()) add(value);
        for (auto* value : model->getDataFields()) add(sofaplugin::toAssistData(value));
        if (auto* links = dynamic_cast<core::BaseLinkContainer*>(model)) {
            for (auto* value : links->getLinks()) add(value);
            for (auto* value : links->getDataIn()) add(value);
            for (auto* value : links->getDataOut()) add(value);
        }
        if (auto* tasks = dynamic_cast<core::TaskContainer*>(model))
            for (auto* value : tasks->getTasks()) {
                add(value);
                for (auto* input : value->get_inputs())
                    if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input)) add(owner, false, false);
                for (auto* output : value->getOutputSignals()) add(output, false, false);
            }
        std::unordered_map<core::InternalDataOwner*, FramePin*> byOwner;
        for (auto& frame : storage) {
            frame->gui->buildFrame(*frame);
            byOwner.emplace(frame->model, frame.get());
        }
        for (auto& frame : storage) {
            if (!frame->task) continue;
            for (auto* input : frame->task->get_inputs())
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    if (auto found = byOwner.find(owner); found != byOwner.end()) frame->taskInputs.push_back(found->second);
            for (auto* output : frame->task->getOutputSignals())
                if (auto found = byOwner.find(output); found != byOwner.end()) frame->taskOutputs.push_back(found->second);
        }
    }
};

SofaObjectFrameNode::SofaObjectFrameNode(SofaObjectRefGui* state)
    : m_impl(std::make_unique<Impl>(state)) {}
SofaObjectFrameNode::~SofaObjectFrameNode() = default;
SofaObjectFrameNode::SofaObjectFrameNode(SofaObjectFrameNode&&) noexcept = default;
SofaObjectFrameNode& SofaObjectFrameNode::operator=(SofaObjectFrameNode&&) noexcept = default;

Vec2d SofaObjectFrameNode::draw(BaseNodeViewer* view, double x, double y, double width, double indent) {
    auto* state = m_impl->state;
    if (!state || !NodeEditor::registerNodeId(state->m_ID, "SofaObjectFrameNode")) return {};
    const Vec4f color = view->get_task_color();
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);
    ed::BeginNode(state->m_ID);
    ed::SetNodePosition(state->m_ID, ImVec2(x + indent, y));
    ed::SetNodeZPosition(state->m_ID, 0);

    const double contentWidth = width - indent;
    const ImVec2 origin = ImGui::GetCursorPos();
    if (m_impl->headerPin) {
        ImGui::SetCursorPosX(origin.x + contentWidth - PIN_ICON_SIZE);
        m_impl->headerPin->draw(view, contentWidth);
        ImGui::SetCursorPos(origin);
    }
    const std::string subtitle = state->m_node->getClassName();
    const float headerWidth = FrameNode::drawHeaderText(contentWidth - 10, state->m_node->getName(), subtitle.c_str()) + 20;
    const float pinWidth = FramePin::drawList(view, m_impl->pins, contentWidth + size_padding_x());
    ImGui::Dummy(ImVec2(contentWidth, 0));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();
    return Vec2d(std::max({contentWidth, static_cast<double>(headerWidth),
                           static_cast<double>(pinWidth)}),
                 ed::GetNodeSize(state->m_ID).y);
}

}
