#pragma once

#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::visual {

class SocketSofa_In : public SocketData_InOut {
public:
    SocketSofa_In(core::BaseDataSignal * p, NodePinGui * pin)
    : SocketData_InOut(p,pin)
    {}

    void notify_connected(BaseSocket* s) override;
};

class SocketSofa_Out : public SocketData_Out {
public:
    SocketSofa_Out(sofaplugin::AssistSofaParamsWrapper * owner, NodePinGui * pin)
    : SocketData_Out(owner,pin)
    , m_sofa_owner(owner)
    {}

    bool canConnect(BaseSocket *p, std::stringstream* err) override {
        if (dynamic_cast<SocketSofa_Out*>(p)) {
            if (err) *err << "Connection failed: SocketSofa_Out rejected.";
            return false;
        }

        std::stringstream e;
        if (p->canConnect(this, &e)) return false; //only create connection in out if the type is not accepted by the socket

        if (sofaplugin::AssistSofaConvFactory::canCast(
                m_sofa_owner->getDataTypeInfo(),
                p->getSocketTypeInfo())) {
            return true;
        }

        if (err) {
            *err << "Connection failed: no valid connection path or cast found. "
                 << "sourceType=" << core::helper::NameDecoder::decodeFullName(m_sofa_owner->getDataTypeInfo())
                 << ", socketType=" << core::helper::NameDecoder::decodeFullName(p->getSocketTypeInfo())
                 << ".";
        }

        return false;
    }

    void connect(BaseSocket * p) override {
        if (p->canConnect(this, NULL)) return; //only create connection in out if the type is not accepted by the socket

        if (sofaplugin::AssistSofaConvFactory::canCast(m_sofa_owner->getDataTypeInfo(),p->getSocketTypeInfo())) {
            m_sofa_owner->setForceCast(p->getSocketTypeInfo());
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

class SofaWrapperGui : public NodePinGui, public InputPin, public OutputPin {
public:

    SofaWrapperGui(sofaplugin::AssistSofaParamsWrapper * wrapper)
    : m_owner(wrapper)
    , m_pin_in(wrapper,this)
    , m_pin_out(wrapper,this)
    {}

    PinType getPinType() override { return PIN_INOUT; }

    bool isVisible() const override {
        return m_pin_in.isVisible() || m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
        m_pin_out.setVisibility(b);
    }

    const char * getName() const override { return m_owner->getName(); }

    float do_draw(BaseNodeViewer * fw,unsigned sz) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        auto name_size = ImGui::CalcTextSize(owner->getName());
        float posX = ImGui::GetCursorPosX();


        m_pin_in.draw(fw);
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + (sz - name_size.x) * 0.5);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - name_size.y)/2);
        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + sz - PIN_ICON_SIZE - size_padding_x());
        m_pin_out.draw(fw);

        return name_size.x;
    }

    SocketSofa_In * getPinDataIn() { return &m_pin_in; }

    SocketSofa_Out * getPinDataOut() { return &m_pin_out; }

    BaseSocket * getInSocket() override { return getPinDataIn(); }

    BaseSocket * getOutSocket() override { return getPinDataOut(); }

    void get_links(std::unordered_set<LinkGui*> & links) override {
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


