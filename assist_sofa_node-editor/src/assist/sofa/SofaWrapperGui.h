#pragma once

#include <assist/visual/drawing/PinGui.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::visual {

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

    core::BaseConnectable::WPtr getBaseConnectable(PinType ) override {
        return m_owner;
    }

    void getLinks(std::vector<LinkGui*> & links) override {

    }

    const std::type_info & getTypeInfo() const override {
        return m_owner.lock()->getTypeInfo();
    }

    ed::PinId getInPinId() override { return m_pin_in.getId(); }

    ed::PinId getOutPinId() override { return m_pin_out.getId(); }

private:
    sofaplugin::SofaParamsWrapper::WPtr m_owner;
    PinIn m_pin_in;
    PinDataOut m_pin_out;
};


}


