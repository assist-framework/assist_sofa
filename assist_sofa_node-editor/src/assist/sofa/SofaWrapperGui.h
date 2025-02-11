#pragma once

#include <assist/visual/drawing/PinGui.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::visual {

class SofaWrapperGui : public NodePinGui {
public:

    SofaWrapperGui(sofaplugin::SofaParamsWrapper::WPtr wrapper)
    : m_owner(wrapper)
    , m_type_info(m_owner.lock()->getTypeInfo())
    {}

    float draw(NodeView * ,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = 0.0;

        float posX = ImGui::GetCursorPosX();

        // ed::BeginPin(m_ID, ed::PinKind::Input);
        // ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        // const int s_PinIconSize = 24;
        // ImColor color = type_to_color(m_info,alpha);
        // ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

        // ed::EndPin();

        std::cout << "DRAW" << std::endl;
        ImGui::Text(owner->getName().c_str());
        // PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);
        // calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        // //        int alpha = INVALID_ALPHA;
        // //        if (owner->isConnected() && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        // bool isConnected = owner->hasInput();

        // if (!isConnected) pin_in->draw(fw,false,INVALID_ALPHA);
        // else if (owner->isLocalValid()) pin_in->draw(fw,true,VALID_ALPHA);
        // else pin_in->draw(fw,isConnected,INVALID_ALPHA);

        // ImGui::SameLine(0);

        // calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        // PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node);
        // ImGui::SetCursorPosX(posX + (size - calc) * 0.5);

        // const int s_PinIconSize = 24;
        // float initY = ImGui::GetCursorPosY() ;
        // ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        // ImGui::Text("%s",owner->getName().c_str());
        // ImGui::SameLine(0);

        // ImGui::SetCursorPosY(initY);
        // ImGui::SetCursorPosX(posX + size - 25);

        // if (owner->isLocalValid()) pin_out->draw(fw,true,INVALID_ALPHA);
        // else pin_out->draw(fw,true,VALID_ALPHA);

        return calc;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool ) override {
        return m_owner;
    }

    void getLinks(std::vector<LinkGui*> & links) override {

    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

private:
    sofaplugin::SofaParamsWrapper::WPtr m_owner;
    const std::type_info & m_type_info;

};


}


