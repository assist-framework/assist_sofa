#pragma once

#include <assist/core/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/sofa/task/SofaExternalObject.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <imgui_internal.h>
#include <GLFW/glfw3.h>

namespace assist::sofaplugin {

class SofaExternalizationWidget : public assist::visual::WidgetData {
public:

	SofaExternalizationWidget(core::BaseTDataContainer<SofaDataWrapper> * p)
	: assist::visual::WidgetData(p)
	, m_data(p)
    {
        m_dataSelected = 0;
        m_transcriptionSelected = 0;
    }

    void internal_draw(float width, float height) override
    {

        if(!(m_data->beginEdit().getSofaObject()))
        {
            ImGui::TextWrapped("No associated sofa object.");
            return;
        }

        auto sofaDatas = m_data->beginEdit().getSofaObject()->getDataFields();

        if(sofaDatas.empty())
        {
            ImGui::TextWrapped("Sofa object doesn't have any data.");
            return;
        }

        std::vector<std::string> sofaDataNames;
        for( auto data : sofaDatas)
        {
            sofaDataNames.push_back(data->getName());
        }
        if(visual::ImGuiMainWindow::WindowFrame::comboSelection(sofaDataNames, m_dataSelected, "Sofa Data"))
        {
            m_transcriptionSelected = 0;
        }

        std::cout<<"Selected type : "<<sofaDatas[m_dataSelected]->getValueTypeInfo()->getTypeName()<<std::endl;
        std::cout<<"Available transcriptions : "<< SofaDataFactory::getFactory()->getsofaToFlowConversionKeys().find(sofaDatas[m_dataSelected]->getValueTypeInfo()->getTypeName())->second<<std::endl;


//        std::vector<std::string> sofaTranscriptionNames;

//        visual::ImGuiMainWindow::WindowFrame::comboSelection(sofaDataNames, m_transcriptionSelected, "Transcription");
//        if(ImGui::Button("Add link"))
//        {
//            m_data->beginEdit().addDataExposition(sofaDataNames[m_selected],);
//            m_data->endEdit();
//        }


	}



private:
	core::BaseTDataContainer<SofaDataWrapper> * m_data;
    unsigned m_dataSelected;
    unsigned m_transcriptionSelected;

};



}

