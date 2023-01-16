#pragma once

#include <ros2/flow/visual/WidgetData.h>
#include <ros2/flow/model/Params.h>
#include <GLFW/glfw3.h>

namespace ros2::flow::sofaplugin {

class SofaVisualParamsWidget : public ros2::flow::visual::WidgetData {
public:

    SofaVisualParamsWidget(flow::Params<std::map<std::string,bool>> * p) : m_data(p) {}

    void draw(float width, float height) override
    {

        for(auto it=m_data->beginEdit().begin(); it != m_data->beginEdit().end(); ++it )
          ImGui::Checkbox(it->first.c_str(), &it->second);

    }

private:
    flow::Params<std::map<std::string,bool>> * m_data;
};



}
