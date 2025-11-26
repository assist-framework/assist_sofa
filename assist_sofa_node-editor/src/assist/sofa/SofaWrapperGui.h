#pragma once

#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::visual {

class SocketSofa_In : public BaseSocket {
public:

    SocketSofa_In(sofaplugin::SofaParamsWrapper * p, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(p) {}

    const char * getName() override { return getOwner()->getName(); }

    const std::type_info& getTypeInfo() const override { return getOwner()->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        int alpha = INVALID_ALPHA;
        if (! getOwner()->isLocalValid()) alpha = VALID_ALPHA;

        bool fill = getOwner()->getLinked() != NULL;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(getOwner()->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    // void update_links() override;

    SocketType type() override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << getOwner() << ") : v=" << getOwner()->isValid() << std::endl;

        if (! std::string(getOwner()->getHelp()).empty()) {
            msg << getOwner()->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        fill_signal_message(msg,getOwner());
        fill_allocator_message(msg,getOwner()->allocator());
    }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    bool canConnect(BaseSocket * p) override { return false; }

    void connect(BaseSocket * p) override {}

    void disconnect(BaseSocket * p) override {}

    void update_links() override {}

private:
    sofaplugin::SofaParamsWrapper * m_owner;
};

class SocketSofa_Out : public BaseSocket {
public:
    SocketSofa_Out(sofaplugin::SofaParamsWrapper * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

        int alpha = INVALID_ALPHA;
        if (m_owner->isLocalValid()) alpha = VALID_ALPHA;

        bool fill = m_owner->isValid();

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    virtual void doubleClickAction(NodeView * ) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) {
            mw->addPopupWidget([this]() {
                auto widget = visual::get_widget(m_owner);
                if (widget) widget->draw();
                return true;
            },m_owner->getName());
        }
    }

    virtual void menuAction(NodeView * ) override {
        if (ImGui::BeginPopup("Pin Menu")) {
            ImGui::Text("%s",m_owner->getName());
            ImGui::Separator();

            auto widget = get_widget(m_owner);
            if (widget) widget->draw();

            ImGui::EndPopup();
        }
        // if (ImGui::BeginPopup("Pin Menu")) {
        // ImGui::Text("%s",c->getName().c_str());
        // ImGui::Separator();

        // w->draw_widget(0,0);

        // ImGui::EndPopup();
        // }
    }

    bool canConnect(BaseSocket * p) override { return false; }

    void connect(BaseSocket * p) override {}

    void disconnect(BaseSocket * p) override {}

    void update_links() override {}

    SocketType type() override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner << ") v=" << m_owner->isValid() << " m=" << m_owner->getNbModification() << std::endl;

         if (! std::string(m_owner->getHelp()).empty()) {
             msg << m_owner->getHelp() << std::endl;
             msg << "****************************" << std::endl;
         }

         fill_signal_message(msg,m_owner);
         fill_allocator_message(msg,m_owner->allocator());
    }

    sofaplugin::SofaParamsWrapper * getOwner() { return m_owner; }

private:
    sofaplugin::SofaParamsWrapper * m_owner;
};

class SofaWrapperGui : public NodePinGui {
public:

    SofaWrapperGui(sofaplugin::SofaParamsWrapper * wrapper)
    : m_owner(wrapper)
    , m_pin_in(wrapper,this)
    , m_pin_out(wrapper,this)
    {}

    const char * getName() { return m_owner->getName(); }

    float do_draw(NodeView * fw,unsigned sz) const override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        double calc = ImGui::CalcTextSize(owner->getName()).x;
        float posX = ImGui::GetCursorPosX();

        m_pin_in.draw(fw);
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + (sz - calc) * 0.5);
        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + sz - 25);
        m_pin_out.draw(fw);

        return calc;
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    SocketSofa_In * getPinDataIn() { return &m_pin_in; }

    SocketSofa_Out * getPinDataOut() { return &m_pin_out; }

    void get_links(std::vector<LinkGui*> & links) {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

private:
    sofaplugin::SofaParamsWrapper * m_owner;
    SocketSofa_In m_pin_in;
    SocketSofa_Out m_pin_out;
};

}


