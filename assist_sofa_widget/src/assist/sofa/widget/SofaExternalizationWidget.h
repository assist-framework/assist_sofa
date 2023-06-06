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


		std::string sofa_name = core::helper::NameDecoder::decodeClassName(*sofaDatas[m_dataSelected]->getValueTypeInfo()->type_info());
		std::string sofa_template = core::helper::NameDecoder::decodeTemplateName(*sofaDatas[m_dataSelected]->getValueTypeInfo()->type_info());
		if(sofa_template.size()) sofa_name += "<" + sofa_template + ">";


		auto conversionKeys = SofaDataFactory::getFactory()->getsofaToFlowConversionKeys().find(sofa_name);

		if(conversionKeys != SofaDataFactory::getFactory()->getsofaToFlowConversionKeys().end())
		{
			m_transcriptionSelected = 0;
			visual::ImGuiMainWindow::WindowFrame::comboSelection(conversionKeys->second, m_transcriptionSelected, "Conversion");
			if(ImGui::Button("Add link"))
			{
				m_data->beginEdit().addDataExposition(sofaDataNames[m_dataSelected],
													  std::make_pair(conversionKeys->first,
																	 conversionKeys->second[m_transcriptionSelected]));
				m_data->endEdit();
			}
		}
		else
		{
			ImGui::TextWrapped("No conversion method available.");
		}

		deleteLink();
        ImGui::Spacing();
	}

	void deleteLink()
	{
		ImGui::Separator();
		ImGui::TextWrapped("Current links.");
		std::vector<std::string> deletedLinks;
        ImGui::Indent();
		for(auto link : m_data->getValue().m_conversionsKeys)
		{
			if(ImGui::Button(   link.first.c_str()))
				deletedLinks.push_back(link.first);
		}
		if(deletedLinks.size())
		{
			for(auto link : deletedLinks)
			{
				m_data->beginEdit().delIndex(link);
			}
			m_data->endEdit();
		}
        ImGui::Unindent();

    }



private:
	core::BaseTDataContainer<SofaDataWrapper> * m_data;
    unsigned m_dataSelected;
    unsigned m_transcriptionSelected;

};



}

