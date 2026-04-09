#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/nodes/DataNode.h>
#include <imgui_internal.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/visual/Utils.h>

namespace assist::sofaplugin {

class SofaVisualParamsWidget : public assist::visual::TBaseWidgetData<std::map<std::string,bool>> {
public:

    SofaVisualParamsWidget(core::BaseData * d)
        : assist::visual::TBaseWidgetData<std::map<std::string,bool>>(d) {}

    void draw(float , float ) override {
        const std::map<std::string,bool> * data = this->getValue();
        if (!data) return;

        ImGui::PushID(this);
        for(auto it=data->begin(); it != data->end(); ++it ) {
            bool b = it->second;
            if (ImGui::Checkbox(it->first.c_str(), &b)) {
                if (auto d = this->beginEdit()) {
                    (*d)[it->first] = b;
                    this->endEdit();
                }
            }
        }
        ImGui::PopID();
    }
};

}

