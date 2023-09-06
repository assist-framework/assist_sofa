#pragma once

#include <assist/core/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofa/SofaObject.h>
#include <assist/core/model/links/Params.h>
#include <imgui_internal.h>
#include <GLFW/glfw3.h>

namespace assist::sofaplugin {

class SofaParamsExporterWidget : public assist::visual::TWidgetData<sofaplugin::SofaObject::SofaParamExporter> {
public:

    typedef TWidgetData<sofaplugin::SofaObject::SofaParamExporter> Inherit;
    typedef typename Inherit::DATA DATA;

    SofaParamsExporterWidget(typename DATA::WPtr p)
    : Inherit(p) {}

    /*void internal_draw(DATA * data, float , float ) override {
        sofaplugin::SofaObject * object = data->getValue().getSofaObject();

        ImGui::PushID(this);
        ImGui::Text("Export params");
        for (auto it=object->getSofaObject()->getDataFields().cbegin();it!=object->getSofaObject()->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * sofa_data = *it;
            std::string dataName = sofa_data->getName();
            if (dataName=="name") continue;
            bool param = object->containsParams(dataName);

            if (ImGui::Checkbox(dataName.c_str(),&param)) {
                if (param) object->addParams(dataName);
                else object->delParams(dataName);
            }
        }
        ImGui::PopID();

        ImGui::Separator();
        ImGui::PushID(this+1);
        ImGui::Text("Export Dataout");
        for (auto it=object->getSofaObject()->getDataFields().cbegin();it!=object->getSofaObject()->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * sofa_data = *it;
            std::string dataName = sofa_data->getName();
            if (dataName=="name") continue;
            bool dataout = object->containsDataout(dataName);

            if (ImGui::Checkbox(dataName.c_str(),&dataout)) {
                if (dataout) object->addDataout(dataName);
                else object->delDataout(dataName);
            }
        }
        ImGui::PopID();

        ImGui::Separator();
        ImGui::PushID(this+2);
        ImGui::Text("Export Datainkin");
        for (auto it=object->getSofaObject()->getDataFields().cbegin();it!=object->getSofaObject()->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * sofa_data = *it;
            std::string dataName = sofa_data->getName();
            if (dataName=="name") continue;
            bool linkin = object->containsLinkin(dataName);

            if (ImGui::Checkbox(dataName.c_str(),&linkin)) {
                if (linkin) object->addLinkin(dataName);
                else object->delLinkin(dataName);
            }
        }
        ImGui::PopID();
    }*/

    void internal_draw(DATA * data, float , float ) override {
        sofaplugin::SofaObject * object = data->getValue().getSofaObject();

        for (auto it=object->getSofaObject()->getDataFields().cbegin();it!=object->getSofaObject()->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * sofa_data = *it;
            std::string dataName = sofa_data->getName();
            if (dataName=="name") continue;
            bool param = object->containsParams(dataName);
            bool dataout = object->containsDataout(dataName);
            bool linkin = object->containsLinkin(dataName);

            ImGui::PushID(this);
            std::stringstream os_param;
            std::stringstream os_dataout;
            std::stringstream os_datain;

            os_param << "##param" << sofa_data->getName();
            os_dataout << "##dataout" << sofa_data->getName();
            os_datain << "##datain" << sofa_data->getName();

            if (ImGui::Checkbox(os_param.str().c_str(),&param)) {
                if (param) object->addParams(dataName);
                else object->delParams(dataName);
            }
            ImGui::SameLine();
            if (ImGui::Checkbox(os_datain.str().c_str(),&linkin)) {
                if (linkin) object->addLinkin(dataName);
                else object->delLinkin(dataName);
            }
            ImGui::SameLine();
            if (ImGui::Checkbox(os_dataout.str().c_str(),&dataout)) {
                if (dataout) object->addDataout(dataName);
                else object->delDataout(dataName);
            }

            ImGui::SameLine();
            ImGui::Text("%s",sofa_data->getName().c_str());
            ImGui::PopID();
        }



        for (auto it=object->getSofaObject()->getLinks().cbegin();it!=object->getSofaObject()->getLinks().cend();it++) {
            sofa::core::objectmodel::BaseLink * sofa_link = *it;
            std::string dataName = sofa_link->getName();

            bool param = object->containsLink(dataName);

            ImGui::PushID(this);
            std::stringstream os_param;

            os_param << "##link" << sofa_link->getName();

            if (ImGui::Checkbox(os_param.str().c_str(),&param)) {
                if (param) object->addLink(dataName);
                else object->delLink(dataName);
            }

            ImGui::SameLine();
            ImGui::Text("%s",sofa_link->getName().c_str());
            ImGui::PopID();
        }
    }
};

}


