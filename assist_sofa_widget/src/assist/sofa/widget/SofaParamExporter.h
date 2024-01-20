#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofaplugin/SofaObject.h>
#include <assist/core/model/links/Params.h>
#include <imgui_internal.h>
#include <assist/visual/MenuNodeFactory.h>
#include <assist/visual/widget/WidgetFactory.h>

namespace assist::sofaplugin {

class SofaComponentMenu : public visual::MenuDrawer {
public:
    /// This is a generic class from which inherits all classes that own data (params, datanode,...)
    /// This is essentially to get a common parent type in order to create component from the factory
    class SofaDataContainer : public assist::core::BaseDataContainer, public sofa::core::objectmodel::DDGNode {
    public:

        SofaDataContainer(sofa::core::objectmodel::BaseData * d)
        : m_modifs(0)
        , m_data(d)
        , m_internalData(this) {
            m_data->addOutput(this);
        }

        virtual ~SofaDataContainer() {
            m_data->delOutput(this);
        }

        void update() override { m_modifs++; }

        void notifyEndEdit() override { m_modifs++; }

        const std::string & getName() const override  { return m_data->getName(); }

        std::string getValueString() const override { return m_data->getValueString(); }

        void setValueString(const char * str) override { m_data->read(str); }

        const void * getValueVoid() override { return m_data->getValueVoidPtr(); }

        void * beginEditVoid() override { return m_data->beginEditVoidPtr(); }

        long getNumberOfModification() const override { return m_modifs; }

        void endEdit() override { m_data->endEditVoidPtr(); }

        const std::type_info& getTypeInfo() const override { return *(m_data->getValueTypeInfo()->type_info()); }

        core::InternalDataContainer & internalData() override { return m_internalData; }

        sofa::core::objectmodel::BaseData * getSofaData() { return m_data; }

    private:
        long m_modifs;
        sofa::core::objectmodel::BaseData * m_data;
        core::InternalDataContainer m_internalData;
    };


    class SofaDataElement : public visual::BaseWidgetData {
    public:

        SofaDataElement(sofa::core::objectmodel::BaseData * t)
        : m_data(t) {
            m_data_container = std::shared_ptr<SofaDataContainer>(new SofaDataContainer(t));
            m_widget = visual::WidgetFactory::getFactory()->create(m_data_container);
        }

        bool isValid() override { return m_widget!=NULL; }

        std::string getPathName() const { return m_data->getOwner()->getName() + "::" + m_data->getName(); }

        void draw(float w,float h) override { m_widget->draw_widget(w,h); }

    private:
        std::shared_ptr<SofaDataContainer> m_data_container;
        sofa::core::objectmodel::BaseData * m_data;
        visual::BaseWidgetData::SPtr m_widget;
    };

    class SofaLinkElement : public visual::BaseWidgetData {
    public:

        SofaLinkElement(sofa::core::objectmodel::BaseLink * t)
        : m_sofa_link(t) {}

        bool isValid() override { return m_sofa_link!=NULL; }

        std::string getPathName() const { return m_sofa_link->getOwner()->getName() + "::" + m_sofa_link->getName(); }

        void draw(float ,float ) override {
            char * inputChar;
            int inputSize = std::max(500,(int) (m_sofa_link->getValueString().size())*2);
            inputChar = new char[inputSize];

            if (m_sofa_link->getSize()==0) strcpy(inputChar,"Not connected");
            else strcpy(inputChar,m_sofa_link->getLinkedPath().c_str());

            if(ImGui::InputText(" ",inputChar,inputSize,ImGuiInputTextFlags_EnterReturnsTrue))
            {
                m_sofa_link->read(std::string(inputChar));
            }
        }

    private:
        sofa::core::objectmodel::BaseLink * m_sofa_link;
    };

    bool accept(core::BaseNode::SPtr node) override { return std::dynamic_pointer_cast<SofaObject>(node)!=NULL; }

    visual::BaseWidgetData::SPtr draw_tree(core::BaseNode::SPtr node) override {
        if (ImGui::BeginMenu("Sofa")) {
            if (ImGui::BeginMenu("Data")) {
                SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

                for (auto it=sofa->getSofaObject()->getDataFields().cbegin();it!=sofa->getSofaObject()->getDataFields().cend();it++) {
                    auto data = *it;

                    if (ImGui::Selectable(data->getName().c_str(), false, ImGuiSelectableFlags_AllowDoubleClick)) {
                        ImGui::EndMenu();
                        ImGui::EndMenu();
                        return visual::BaseWidgetData::SPtr(new SofaDataElement(data));
                    }
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Links")) {
                SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

                for (auto it=sofa->getSofaObject()->getLinks().cbegin();it!=sofa->getSofaObject()->getLinks().cend();it++) {
                    auto link = *it;

                    if (ImGui::Selectable(link->getName().c_str(), false, ImGuiSelectableFlags_AllowDoubleClick)) {
                        ImGui::EndMenu();
                        ImGui::EndMenu();
                        return visual::BaseWidgetData::SPtr(new SofaLinkElement(link));
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }

        return NULL;
    }
};

class SofaParamExporterMenu : public visual::MenuDrawer {
public:

    bool accept(core::BaseNode::SPtr node) override { return std::dynamic_pointer_cast<SofaObject>(node)!=NULL; }

    visual::BaseWidgetData::SPtr draw_tree(core::BaseNode::SPtr node) override {
        SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(node);

        if (ImGui::BeginMenu("SofaParamExporter")) {
//            return visual::BaseWidgetData::SPtr(new SofaParamExporterElement(sofa));
            ImGui::PushID((long) node.get());

            for (auto it=sofa->getSofaObject()->getDataFields().cbegin();it!=sofa->getSofaObject()->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData * sofa_data = *it;
                std::string dataName = sofa_data->getName();
                if (dataName=="name") continue;
//                bool param = object->containsParams(dataName);
                bool dataout = sofa->containsDataout(dataName);
                bool linkin = sofa->containsLinkin(dataName);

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
                    if (linkin) sofa->addLinkin(dataName);
                    else sofa->delLinkin(dataName);
                }
                ImGui::SameLine();
                if (ImGui::Checkbox(os_dataout.str().c_str(),&dataout)) {
                    if (dataout) sofa->addDataout(dataName);
                    else sofa->delDataout(dataName);
                }

                ImGui::SameLine();
                ImGui::Text("%s",sofa_data->getName().c_str());
                ImGui::PopID();
            }



            for (auto it=sofa->getSofaObject()->getLinks().cbegin();it!=sofa->getSofaObject()->getLinks().cend();it++) {
                sofa::core::objectmodel::BaseLink * sofa_link = *it;
                std::string dataName = sofa_link->getName();

                bool param = sofa->containsLink(dataName);

                ImGui::PushID(this);
                std::stringstream os_param;

                os_param << "##link" << sofa_link->getName();

                if (ImGui::Checkbox(os_param.str().c_str(),&param)) {
                    if (param) sofa->addLink(dataName);
                    else sofa->delLink(dataName);
                }

                ImGui::SameLine();
                ImGui::Text("%s",sofa_link->getName().c_str());
                ImGui::PopID();
            }

            ImGui::PopID();
            ImGui::EndMenu();
        }

        return NULL;
    }
};

}


