#pragma once

#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::visual {

class SofaWrapperGui : public BaseDataNodePin {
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

    SocketData_In * getPinDataIn() { return &m_pin_in; }

    SocketData_Out * getPinDataOut() { return &m_pin_out; }

    BaseSocket * getDataSocket() override { return getPinDataOut(); }

    void get_links(std::vector<LinkGui*> & links) {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

private:
    sofaplugin::SofaParamsWrapper * m_owner;
    SocketData_In m_pin_in;
    SocketData_Out m_pin_out;
};

}


