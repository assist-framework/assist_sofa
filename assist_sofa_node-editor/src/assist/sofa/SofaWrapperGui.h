#pragma once

#include <assist/visual/drawing/Socket.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::visual {

class SofaWrapperGui : public NodePinGui {
public:

    SofaWrapperGui(sofaplugin::SofaParamsWrapper * wrapper)
    : m_owner(wrapper)
#ifdef NOINPUT
    , m_pin_in(wrapper)
    , m_pin_out(wrapper)
#endif
    {}

    const char * getName() { return m_owner->getName(); }

    float draw(NodeView * fw,unsigned sz) override {
#ifdef NOINPUT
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
#endif
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

#ifdef NOINPUT
    SocketDataLinkIn * getPinDataIn() { return &m_pin_in; }

    SocketDataLinkOut * getPinDataOut() { return &m_pin_out; }
#endif

    void get_links(std::vector<LinkGui*> & links) {
#ifdef NOINPUT
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
#endif
    }

private:
    sofaplugin::SofaParamsWrapper * m_owner;
#ifdef NOINPUT
    SocketDataLinkIn m_pin_in;
    SocketDataLinkOut m_pin_out;
#endif
};


}


