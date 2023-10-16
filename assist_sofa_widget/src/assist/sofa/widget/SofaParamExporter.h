#pragma once

#include <assist/core/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofa/SofaObject.h>
#include <assist/core/model/links/Params.h>
#include <imgui_internal.h>
#include <GLFW/glfw3.h>
#include <assist/core/visual/MenuNodeFactory.h>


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




class SofaComponentMenu : public visual::MenuDrawer {
public:

    class SofaDataElement : public visual::MenuSelectionElement {
    public:

        SofaDataElement(sofa::core::objectmodel::BaseData * t)
        : m_sofa_data(t) {}

        void draw(float ,float ) override {
            char * inputChar;
            int inputSize = std::max(500,(int) (m_sofa_data->getValueString().size())*2);
            inputChar = new char[inputSize];
            strcpy(inputChar,m_sofa_data->getValueString().c_str());
            if(ImGui::InputText(" ",inputChar,inputSize))
            {
                m_sofa_data->read(std::string(inputChar));
            }
        }

        void * getVoid() override {
            return m_sofa_data;
        }

    private:
        sofa::core::objectmodel::BaseData * m_sofa_data;
    };

    bool canCast(core::BaseNode::SPtr node) override { return std::dynamic_pointer_cast<SofaObject>(node)!=NULL; }

    bool isSelected(sofa::core::objectmodel::BaseData * data, visual::MenuSelectionDrawer * drawer) {
        return drawer->getSelectedElement() != NULL &&
               drawer->getSelectedElement()->getVoid() == data &&
               std::dynamic_pointer_cast<SofaDataElement>(drawer->getSelectedElement());
    }

    void draw_tree(core::BaseNode::SPtr node, visual::MenuSelectionDrawer * drawer) override {
        if (ImGui::TreeNode("Sofa")) {
            SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

            for (auto it=sofa->getSofaObject()->getDataFields().cbegin();it!=sofa->getSofaObject()->getDataFields().cend();it++) {
                auto data = *it;

                bool selected = isSelected(data,drawer);

                if (ImGui::Selectable(data->getName().c_str(), selected, ImGuiSelectableFlags_AllowDoubleClick)) {
                    drawer->setMenuSelectedElement(visual::MenuSelectionElement::SPtr(new SofaDataElement(data)));
                }

                if (selected) drawer->getSelectedElement()->keep();
            }
            ImGui::TreePop();
        }
    }

    void draw_tab(core::BaseNode::SPtr node, visual::MenuSelectionDrawer * drawer) override {
        if (ImGui::BeginTabItem("Sofa")) {
            if (ImGui::TreeNode("Sofa")) {
                SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

                for (auto it=sofa->getSofaObject()->getDataFields().cbegin();it!=sofa->getSofaObject()->getDataFields().cend();it++) {
                    auto data = *it;

                    bool selected = isSelected(data,drawer);

                    if (ImGui::Selectable(data->getName().c_str(), selected, ImGuiSelectableFlags_AllowDoubleClick)) {
                        drawer->setMenuSelectedElement(visual::MenuSelectionElement::SPtr(new SofaDataElement(data)));
                    }

                    if (selected) drawer->getSelectedElement()->keep();
                }
                ImGui::TreePop();
            }

            ImGui::EndTabItem();
        }
    }
};

}


