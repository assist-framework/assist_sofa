#pragma once

#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::visual {

class SocketSofa_In : public SocketData_In {
public:
    SocketSofa_In(core::BaseDataSignal * p, NodePinGui * pin)
    : SocketData_In(p,pin)
    {}

    void notify_connected(BaseSocket* s) override;
};

class SocketSofa_Out : public SocketData_Out {
public:
    SocketSofa_Out(sofaplugin::AssistSofaParamsWrapper * owner, NodePinGui * pin)
    : SocketData_Out(owner,pin)
    , m_sofa_owner(owner)
    {}

    bool canConnect(BaseSocket * p) override {
        if(dynamic_cast<SocketSofa_Out*>(p)) return false; // prevent infinite loop
        if (p->canConnect(this)) return false;
        return sofaplugin::AssistSofaConvFactory::canCast(m_sofa_owner->getTypeInfo(),p->getTypeInfo()); // m_sofa_owner->forward_signal_event();
    }

    void connect(BaseSocket * p) override {
        if (p->canConnect(this)) return;
        if (sofaplugin::AssistSofaConvFactory::canCast(m_sofa_owner->getTypeInfo(),p->getTypeInfo())) {
            m_sofa_owner->setForceCast(&p->getTypeInfo());
            p->connect(this);
            m_sofa_owner->clearForceCast();
        }
    }

    void disconnect(BaseSocket * ) override {}

    void update_links() override {}

    void notify_connected(BaseSocket* s) override;

private:
    sofaplugin::AssistSofaParamsWrapper * m_sofa_owner;
};

class SofaWrapperGui : public NodePinGui, public OutputPin {
public:

    SofaWrapperGui(sofaplugin::AssistSofaParamsWrapper * wrapper)
    : m_owner(wrapper)
    , m_pin_in(wrapper,this)
    , m_pin_out(wrapper,this)
    {}


    bool isVisible() const override {
        return m_pin_in.isVisible() || m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
        m_pin_out.setVisibility(b);
    }

    const char * getName() const override { return m_owner->getName(); }

    float do_draw(NodeView * fw,unsigned sz) override {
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

    BaseSocket * getOutSocket() override { return getPinDataOut(); }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    sofaplugin::AssistSofaParamsWrapper * m_owner;
    SocketSofa_In m_pin_in;
    SocketSofa_Out m_pin_out;
};

}


