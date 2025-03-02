#pragma once

#include <assist/visual/drawing/PinGui.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/sofaplugin/SofaObject.h>

namespace assist::visual {

class BaseSofaObjectRefGui : public NodeActionGui, public core::InternalDataContainer::InternalData {
public:
    typedef std::shared_ptr<BaseSofaObjectRefGui> SPtr;
    typedef std::weak_ptr<BaseSofaObjectRefGui> WPtr;

    virtual Vec2d getSize() = 0 ;

    virtual void draw(NodeView * fw, double x, double y,double sz_x) = 0;

    virtual void getLinks(std::vector<LinkGui*> & c) = 0;

    virtual void update_links() = 0;
};


class SofaWarpObjectGui : public BaseSofaObjectRefGui{
public:

    typedef std::shared_ptr<SofaWarpObjectGui> SPtr;
    typedef std::weak_ptr<SofaWarpObjectGui> WPtr;

    SofaWarpObjectGui(sofaplugin::BaseSofaObjectWrapper::WPtr node)
    : m_ID(this)
    , m_node(node)
    {}

    virtual ~SofaWarpObjectGui() { }

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {
    }

    void menuAction(NodeView * /*fw*/) {
    }

    void drawTreeMenu(NodeView * fw) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    std::string getInternalDataName() { return std::string("SofaRef"); }

    inline ed::NodeId getId() const { return m_ID; }


    Vec2d getSize() {
        auto sz = ed::GetNodeSize(getId());
        return Vec2d(sz[0]-20,sz[1]);
    }

    void drawHeader(NodeView * fw,double sz_x) {
        auto n = m_node.lock();
        if (!n) return;

        std::string taskType = std::string("Warp-SOFA<") +
                               n->getClassName()
                               + std::string(">")
            ;

        double name_size = ImGui::CalcTextSize(n->getName().c_str()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - name_size * 0.5,
                                   posc[1]));

        ImGui::TextUnformatted(n->getName().c_str());

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - class_template_size * 0.5,
                                   posc[1] + 15));
        ImGui::TextUnformatted(taskType.c_str());

        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x-20, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    void drawPins(NodeView * fw,double sz_x) {}

    void update_links() {}

    void getLinks(std::vector<LinkGui*> & c) {}

    Vec4f getColor(NodeView * fw) {
        return fw->get_task_color();;
    }

    void draw(NodeView * fw, double x, double y,double sz_x) {
        auto n = m_node.lock();
        if (!n) return;

        Vec4f c = getColor(fw);

        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

        ed::BeginNode(m_ID);

        ed::SetNodePosition(getId(), ImVec2(x,y));
        // // ImVec2 posc = ImGui::GetCursorPos();
        // // node_param.cursor_position = Vec2d(posc.x,posc.y);
        ImGui::Dummy(ImVec2(sz_x-10,0));

        drawHeader(fw,sz_x);
        drawPins(fw,sz_x);

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();
    }

private:
    ed::NodeId m_ID;
    sofaplugin::BaseSofaObjectWrapper::WPtr m_node;
};

class SofaWrapperGui : public NodePinGui {
public:

    SofaWrapperGui(sofaplugin::SofaParamsWrapper::WPtr wrapper)
    : m_owner(wrapper)
    , m_pin_in(this)
    , m_pin_out(this)
    {}

    float draw(NodeView * fw,unsigned sz) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        double calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        float posX = ImGui::GetCursorPosX();

        m_pin_in.draw(fw);
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + (sz - calc) * 0.5);
        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + sz - 35);
        m_pin_out.draw(fw);

        return calc;
    }

    core::BaseConnectable::WPtr getBaseConnectable(PinType ) override { return m_owner; }

    const std::type_info & getTypeInfo() const override { return m_owner.lock()->getTypeInfo(); }

    ed::PinId getInPinId() override { return m_pin_in.getId(); }

    ed::PinId getOutPinId() override { return m_pin_out.getId(); }

private:
    sofaplugin::SofaParamsWrapper::WPtr m_owner;
    PinIn m_pin_in;
    PinDataOut m_pin_out;
};


}


