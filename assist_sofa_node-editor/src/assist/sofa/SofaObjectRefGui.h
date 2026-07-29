#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/VisualFactory.h>

namespace assist::visual {

static void drawSofaIcon(ImDrawList* drawList, const ImRect& rect, ImU32 color, SocketType type, ImU32 innerColor);

class SocketSofaObjectAccessor_Out : public SocketData_Out {
public:
    SocketSofaObjectAccessor_Out(core::BaseDataOut * owner, NodePinGui * pin)
    : SocketData_Out(owner,pin)
    {}

    void drawIcon() const override {
        int alpha = INVALID_ALPHA;

        if (m_owner->getLinked() && m_owner->getLinked()->isValid())
            alpha = VALID_ALPHA;

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            drawSofaIcon(drawList,rect,color,OUTPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }
};


class SofaObjectAccessorGui : public NodePinGui, public OutputPin {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    SofaObjectAccessorGui(core::BaseDataOut *  l)
        : m_owner(l)
        , m_pin_out(l, this)
    {}

    virtual ~SofaObjectAccessorGui () {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;
    
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - PIN_ICON_SIZE - size_padding_x());
        m_pin_out.draw(fw);

        return PIN_ICON_SIZE;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    friend class SofaObjectRefGui;
    core::BaseDataOut * m_owner;
    SocketSofaObjectAccessor_Out m_pin_out;
};



class SofaObjectRefGui : public NodeActionGui, public core::InternalData {
public:

    SofaObjectRefGui(sofaplugin::AssistSofaObjectWrapper * node)
    : m_ID(this)
    , m_node(node)
    {
        m_has_pin = false;
    }
    virtual ~SofaObjectRefGui() { }

    void dragAction(BaseNodeViewer * /*fw*/, Vec2d /*displacement*/) override {}

    void resizeAction(BaseNodeViewer * /*fw*/) override {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    // void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override {};

    void menuAction(BaseNodeViewer * /*fw*/) override {
        static char s_filter[256];

        ImGui::Text("%s",m_node->getName());

        ImGui::InputText("Filter", s_filter, 256);
        auto filter = visual::to_lower(s_filter);

        ImGui::Separator();

        if(ImGui::TreeNode("Pins")) {
            for (auto c : m_node->getConnectable()) {
                if (!filter.empty()) {
                    auto match = visual::to_lower(c->getName()).find(filter) != std::string::npos;
                    if (!match) continue;
                }
                auto pin = NodeEditor::toPinGui(c);

                // if(pin->is_forced_visible)
                //     ImGui::BeginDisabled();

                ImGui::PushID(c);
                bool b = pin->isVisible();
                if (ImGui::Checkbox(c->getName(), &b)) {
                    pin->setVisible(b);
                }

                ImGui::PopID();

                // if(pin->is_forced_visible)
                //     ImGui::EndDisabled();

                // bool exported = m_show_sofa.contains(c);
                // if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                //     if (exported) m_show_sofa.insert(c);
                //     else m_show_sofa.erase(c);
                // }
            }
            ImGui::TreePop();
        }
    }

    void drawTreeMenu(BaseNodeViewer * /*fw*/) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        std::string path = m_node->getSofa()->getPathName();

        if (mw) {
            mw->addPopupWidget([this]() {
                visual::TabViewFactory::invoke(m_node);
                return true;
            },path);
        }
    }

    std::string getInternalDataName() { return std::string("SofaRef"); }

    ed::NodeId getId() const override { return m_ID; }

    float drawHeader(BaseNodeViewer * fw,double sz_x) {
        std::string taskType = m_node->getClassName();

        double name_size = ImGui::CalcTextSize(m_node->getName()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::SetCursorPosX(posc.x + sz_x - PIN_ICON_SIZE);
        auto pin = NodeEditor::toPinGui(m_node->getDataInterface());
        pin->draw(fw,sz_x);
        ImGui::SetCursorPos(posc);

        ImGui::SetCursorPosX(posc[0] + (sz_x - name_size - 10) * 0.5);
        ImGui::TextUnformatted(m_node->getName());

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::SetCursorPosX(posc[0] + (sz_x - class_template_size - 10) * 0.5);
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();



        return std::max(name_size,class_template_size)+20;
    }

    float drawPins(BaseNodeViewer * fw,double sz_x) {

        auto res =core::makeMultiIterable<NodePinGui>();
        res.addTransform(m_node->getParams(),[](auto p) { return NodeEditor::toPinGui(p); });
        res.addTransform(m_node->getDataFields(),[](auto p) { return NodeEditor::toPinGui(sofaplugin::toAssistData(p)); });

        if (auto* link_container = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
            res.addTransform(link_container->getLinks(),[](auto p) { return NodeEditor::toPinGui(p); });
            res.addTransform(link_container->getDataIn(),[](auto p) { return NodeEditor::toPinGui(p); });
            res.addTransform(link_container->getDataOut(),[](auto p) { return NodeEditor::toPinGui(p); });
        }

        if (auto* task_container = dynamic_cast<core::TaskContainer*>(m_node))
            res.addTransform(task_container->getTasks(),[](auto p) { return NodeEditor::toPinGui(p); });

        return NodeEditor::drawPins(fw,std::move(res),sz_x);
    }

    Iterable<BaseSocket> input_sockets() {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto s : m_node->getConnectable()) {
            if (auto pin = NodeEditor::toPinGui(s)) {
                res.add(pin->input_sockets());
            }
        }

        return res;
    }

    Iterable<BaseSocket> output_sockets() {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto s : m_node->getConnectable()) {
            if (auto pin = NodeEditor::toPinGui(s)) {
                res.add(pin->output_sockets());
            }
        }

        return res;
    }

    void get_links(std::unordered_set<LinkGui*> & links) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(*it);
            if( wrapper==NULL) continue;

            auto data_link = NodeEditor::toPinGui(wrapper);
            if (data_link) data_link->get_links(links);
        }

        if (auto node = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(m_node)) {
            for (auto it=node->getDataIn().cbegin();it!=node->getDataIn().cend();it++) {
                auto data_link = NodeEditor::toPinGui(*it);
                data_link->get_links(links);
            }
            for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
                auto data_link = NodeEditor::toPinGui(*it);
                data_link->get_links(links);
            }

            for (auto link : node->core::BaseLinkContainer::getLinks()) {
                auto data_link = NodeEditor::toPinGui(link);
                data_link->get_links(links);
            }
            for(core::BaseLocalTask* task : node->getTasks()) {
                auto task_link = NodeEditor::toPinGui(task);
                if(!task_link) continue;

                task_link->get_links(links);
            }
        }
    }

    Vec4f getColor(BaseNodeViewer * fw) {
        return fw->get_task_color();
    }

    Vec2d draw_in_sofa(BaseNodeViewer * fw, double x, double y, double sz_x,double inc) {
        Vec4f c = getColor(fw);

        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

        ed::BeginNode(m_ID);
        ed::SetNodePosition(getId(), ImVec2(x+inc,y));
        ed::SetNodeZPosition(getId(),0);

        float header_sz = drawHeader(fw,sz_x-inc);
        float pin_sz = drawPins(fw,sz_x-inc + size_padding_x());

        ImGui::Dummy(ImVec2(sz_x-inc,0));

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        return Vec2d(std::max(header_sz,pin_sz),
                     ed::GetNodeSize(getId()).y);
    }

    void export_pin(core::BaseConnectable* c) { m_hidden_assist.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_hidden_assist.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_hidden_assist.find(c) == m_hidden_assist.cend(); }

    sofaplugin::AssistSofaObjectWrapper * getNode() { return m_node; }

private:
    ed::NodeId m_ID;
    sofaplugin::AssistSofaObjectWrapper * m_node;
    std::set<core::BaseConnectable*> m_hidden_assist;
    // std::set<sofaplugin::SofaParamsWrapper*> m_show_sofa;
    bool m_has_pin;
};

void drawSofaIcon(
    ImDrawList* drawList,
    const ImRect& rect,
    ImU32 color,
    SocketType /*type*/,
    ImU32 innerColor)
{
    const float rect_w =
        rect.GetWidth();


    const float outlineScale =
        rect_w / 24.0f;

    ImVec2 center((rect.Min.x + rect.Max.x) * 0.5, (rect.Min.y + rect.Max.y) * 0.5);
    ImVec2 left(-0.5, 0.5), right(0.5, 0.5), top(0, -0.4);

    drawList->PathClear();

    drawList->PathLineTo(center + 0.5 * rect_w * left);
    drawList->PathLineTo(center + 0.5 * rect_w * right);
    drawList->PathLineTo(center + 0.5 * rect_w * top);
    drawList->PathLineTo(center + 0.5 * rect_w * left);

    if (innerColor & 0xFF000000)
    {
        drawList->AddConvexPolyFilled(
            drawList->_Path.Data,
            drawList->_Path.Size,
            innerColor);
    }

    drawList->PathStroke(
        color,
        false,
        2.0f * outlineScale);
}


}

