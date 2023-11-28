#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofaplugin/SofaObject.h>
#include <assist/core/model/links/Params.h>
#include <imgui_internal.h>
#include <assist/visual/utils/MenuNodeFactory.h>
#include <assist/visual/widget/WidgetFactory.h>

namespace assist::sofaplugin {

class SofaComponentMenu : public visual::MenuDrawer {
public:
    /// This is a generic class from which inherits all classes that own data (params, datanode,...)
    /// This is essentially to get a common parent type in order to create component from the factory
    class SofaDataContainer : public assist::core::BaseDataContainer {
    public:

        SofaDataContainer(sofa::core::objectmodel::BaseData * d)
        : m_data(d)
        , m_internalData(this) {}

        const std::string & getName() const override  { return m_data->getName(); }

        std::string getValueString() const override { return m_data->getValueString(); }

        void setValueString(const char * str) override { m_data->read(str); }

        const void * getValueVoid() override { return m_data->getValueVoidPtr(); }

        void * beginEditVoid() override { return m_data->beginEditVoidPtr(); }

        long getNumberOfModification() const override { return 0; }

        void endEdit() override { m_data->endEditVoidPtr(); }

        const std::type_info& getTypeInfo() const override { return *(m_data->getValueTypeInfo()->type_info()); }

        core::InternalDataContainer & internalData() override { return m_internalData; }

        sofa::core::objectmodel::BaseData * getSofaData() { return m_data; }

    private:
        sofa::core::objectmodel::BaseData * m_data;
        core::InternalDataContainer m_internalData;
    };


    class SofaDataElement : public visual::MenuSelectionElement {
    public:

        SofaDataElement(sofa::core::objectmodel::BaseData * t) {
            m_data_container = std::shared_ptr<SofaDataContainer>(new SofaDataContainer(t));
//            m_widget = assist::visual::WidgetFactory::create(m_data);
        }

        void draw(float w,float h) override {
//            char * inputChar;
//            int inputSize = std::max(500,(int) (m_sofa_data->getValueString().size())*2);
//            inputChar = new char[inputSize];
//            strcpy(inputChar,m_sofa_data->getValueString().c_str());
//            if(ImGui::InputText(" ",inputChar,inputSize))
//            {
//                m_sofa_data->read(std::string(inputChar));
//            }


            auto data = m_data_container->internalData().get<visual::WidgetData>();
            if (data) data->draw(w,h);
            else {
                auto new_data = visual::WidgetFactory::getFactory()->create(m_data_container);
                if (new_data) {
                    m_data_container->internalData().set<visual::WidgetData>(new_data);
                    new_data->draw(w,h);
                }
            }
        }

        void * getVoid() override {
            return m_data_container->getSofaData();
        }

    private:
        std::shared_ptr<SofaDataContainer> m_data_container;
    };

    class SofaLinkElement : public visual::MenuSelectionElement {
    public:

        SofaLinkElement(sofa::core::objectmodel::BaseLink * t)
        : m_sofa_link(t) {}

        void draw(float ,float ) override {
            char * inputChar;
            int inputSize = std::max(500,(int) (m_sofa_link->getValueString().size())*2);
            inputChar = new char[inputSize];
            strcpy(inputChar,m_sofa_link->getValueString().c_str());
            if(ImGui::InputText(" ",inputChar,inputSize))
            {
                m_sofa_link->read(std::string(inputChar));
            }
        }

        void * getVoid() override {
            return m_sofa_link;
        }

    private:
        sofa::core::objectmodel::BaseLink * m_sofa_link;
    };

    bool canCast(core::BaseNode::SPtr node) override { return std::dynamic_pointer_cast<SofaObject>(node)!=NULL; }

    bool isSelected(sofa::core::objectmodel::BaseData * data, visual::MenuSelectionDrawer * drawer) {
        return drawer->getSelectedElement() != NULL &&
               drawer->getSelectedElement()->getVoid() == data &&
               std::dynamic_pointer_cast<SofaDataElement>(drawer->getSelectedElement());
    }

    bool isSelected(sofa::core::objectmodel::BaseLink * link, visual::MenuSelectionDrawer * drawer) {
        return drawer->getSelectedElement() != NULL &&
               drawer->getSelectedElement()->getVoid() == link &&
               std::dynamic_pointer_cast<SofaLinkElement>(drawer->getSelectedElement());
    }

    void draw_tree(core::BaseNode::SPtr node, visual::MenuSelectionDrawer * drawer) override {
        if (ImGui::TreeNode("Sofa:Data")) {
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

        if (ImGui::TreeNode("Sofa:Links")) {
            SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

            for (auto it=sofa->getSofaObject()->getLinks().cbegin();it!=sofa->getSofaObject()->getLinks().cend();it++) {
                auto link = *it;

                bool selected = isSelected(link,drawer);

                if (ImGui::Selectable(link->getName().c_str(), selected, ImGuiSelectableFlags_AllowDoubleClick)) {
                    drawer->setMenuSelectedElement(visual::MenuSelectionElement::SPtr(new SofaLinkElement(link)));
                }

                if (selected) drawer->getSelectedElement()->keep();
            }
            ImGui::TreePop();
        }
    }

    void draw_tab(core::BaseNode::SPtr node, visual::MenuSelectionDrawer * drawer) override {
        if (ImGui::BeginTabItem("Sofa")) {
            if (ImGui::TreeNode("Data")) {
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

            if (ImGui::TreeNode("Links")) {
                SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

                for (auto it=sofa->getSofaObject()->getLinks().cbegin();it!=sofa->getSofaObject()->getLinks().cend();it++) {
                    auto link = *it;

                    bool selected = isSelected(link,drawer);

                    if (ImGui::Selectable(link->getName().c_str(), selected, ImGuiSelectableFlags_AllowDoubleClick)) {
                        drawer->setMenuSelectedElement(visual::MenuSelectionElement::SPtr(new SofaLinkElement(link)));
                    }

                    if (selected) drawer->getSelectedElement()->keep();
                }
                ImGui::TreePop();
            }

            ImGui::EndTabItem();
        }
    }
};

class SofaParamExporterMenu : public visual::MenuDrawer {
public:

    class SofaParamExporterElement : public visual::MenuSelectionElement {
    public:

        SofaParamExporterElement(SofaObject::WPtr t)
        : m_sofa(t) {}

        void draw(float ,float ) override {
            auto dn = m_sofa.lock();
            if (! dn) return;

            sofaplugin::SofaObject * object = dn.get();

            for (auto it=object->getSofaObject()->getDataFields().cbegin();it!=object->getSofaObject()->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData * sofa_data = *it;
                std::string dataName = sofa_data->getName();
                if (dataName=="name") continue;
//                bool param = object->containsParams(dataName);
                bool dataout = object->containsDataout(dataName);
                bool linkin = object->containsLinkin(dataName);

                ImGui::PushID(this);
//                std::stringstream os_param;
                std::stringstream os_dataout;
                std::stringstream os_datain;

//                os_param << "##param" << sofa_data->getName();
                os_dataout << "##dataout" << sofa_data->getName();
                os_datain << "##datain" << sofa_data->getName();

//                if (ImGui::Checkbox(os_param.str().c_str(),&param)) {
//                    if (param) object->addParams(dataName);
//                    else object->delParams(dataName);
//                }
//                ImGui::SameLine();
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

        void * getVoid() override {
            auto dn = m_sofa.lock();
            if (! dn) return NULL;
            return dn.get();
        }

    private:
        SofaObject::WPtr m_sofa;
    };

    bool canCast(core::BaseNode::SPtr node) override { return std::dynamic_pointer_cast<SofaObject>(node)!=NULL; }

    bool isSelected(SofaObject * data, visual::MenuSelectionDrawer * drawer) {
        return drawer->getSelectedElement() != NULL &&
               drawer->getSelectedElement()->getVoid() == data &&
               std::dynamic_pointer_cast<SofaParamExporterElement>(drawer->getSelectedElement());
    }

    void draw_tree(core::BaseNode::SPtr node, visual::MenuSelectionDrawer * drawer) override {
        SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

        bool selected = isSelected(sofa.get(),drawer);

        if (ImGui::Selectable("ParamExporter", selected, ImGuiSelectableFlags_AllowDoubleClick)) {
            drawer->setMenuSelectedElement(visual::MenuSelectionElement::SPtr(new SofaParamExporterElement(sofa)));
        }

        if (selected) drawer->getSelectedElement()->keep();
    }

    void draw_tab(core::BaseNode::SPtr node, visual::MenuSelectionDrawer * drawer) override {
        if (ImGui::BeginTabItem("ParamExporter")) {
            SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

            bool selected = isSelected(sofa.get(),drawer);

            if (selected) drawer->getSelectedElement()->keep();
            else drawer->setMenuSelectedElement(visual::MenuSelectionElement::SPtr(new SofaParamExporterElement(sofa)));

            ImGui::EndTabItem();
        }
    }
};

}


