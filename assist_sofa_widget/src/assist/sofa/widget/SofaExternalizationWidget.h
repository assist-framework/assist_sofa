#pragma once

#include <assist/core/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/sofa/task/BaseSofaObject.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <imgui_internal.h>
#include <GLFW/glfw3.h>

namespace assist::sofaplugin {

class SofaExternalizationWidget : public assist::visual::TWidgetData<SofaDataWrapper> {
public:

    typedef assist::visual::TWidgetData<SofaDataWrapper> Inherit;
    typedef typename Inherit::DATA DATA;

    SofaExternalizationWidget(typename DATA::WPtr p)
    : Inherit(p)
    {
        m_dataSelected = 0;
        m_transcriptionSelected = 0;
    }

    void internal_draw(DATA * data, float width, float height) override
    {

        if(!(data->beginEdit().getSofaObject()))
        {
            ImGui::TextWrapped("No associated sofa object.");
            return;
        }

        auto sofaDatas = data->beginEdit().getSofaObject()->getDataFields();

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
        if(visual::comboSelection(sofaDataNames, m_dataSelected, "Sofa Data"))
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
			visual::comboSelection(conversionKeys->second, m_transcriptionSelected, "Conversion");
			if(ImGui::Button("Add link"))
			{
                data->beginEdit().addDataExposition(sofaDataNames[m_dataSelected],
													  std::make_pair(conversionKeys->first,
																	 conversionKeys->second[m_transcriptionSelected]));
                data->endEdit();
			}
		}
		else
		{
			ImGui::TextWrapped("No conversion method available.");
		}

        deleteLink(data);
        ImGui::Spacing();
	}

    void deleteLink(DATA * data)
	{
		ImGui::Separator();
		ImGui::TextWrapped("Current links.");
		std::vector<std::string> deletedLinks;
        ImGui::Indent();
        for(auto link : data->getValue().m_conversionsKeys)
		{
			if(ImGui::Button(   link.first.c_str()))
				deletedLinks.push_back(link.first);
		}
		if(deletedLinks.size())
		{
			for(auto link : deletedLinks)
			{
                data->beginEdit().delIndex(link);
			}
            data->endEdit();
		}
        ImGui::Unindent();

    }



private:
    unsigned m_dataSelected;
    unsigned m_transcriptionSelected;

};



}

