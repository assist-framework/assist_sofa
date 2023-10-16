#pragma once

#include <assist/core/visual/widget/WidgetData.h>
#include <assist/core/model/DataNode.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/model/links/Params.h>
#include <imgui_internal.h>
#include <GLFW/glfw3.h>


namespace assist::sofaplugin {

class SofaVisualParamsWidget : public assist::visual::TWidgetData<std::map<std::string,bool>> {
public:

    typedef TWidgetData<std::map<std::string,bool>> Inherit;
    typedef typename Inherit::DATA DATA;

    SofaVisualParamsWidget(typename DATA::WPtr p)
    : Inherit(p) {}

    void internal_draw(DATA * data, float , float ) override {
        ImGui::PushID(this);
        for(auto it=data->beginEdit().begin(); it != data->beginEdit().end(); ++it ) {
            bool b = it->second;
            ImGui::Checkbox(it->first.c_str(), &b);
            it->second = b;
        }
        ImGui::PopID();
    }
};



template<class T>
class SofaSimulationWidget : public assist::visual::TWidgetData<T> {
public:

    typedef typename assist::visual::TWidgetData<T> Inherit;
    typedef typename Inherit::DATA DATA;

    SofaSimulationWidget(typename DATA::WPtr p)
    : Inherit(p) {}

    void internal_draw(DATA * data, float width, float height) override
    {
        if(data == NULL) return;
//		if(height>=0) //Il it is the node widget and not the left pane
//		{
//			ImGui::PushItemWidth(width);
//			ImGui::Text("Tree node view only available on left pane.");
//			ImGui::PopItemWidth();
//			return;
//		}

        sofa::simulation::Node::SPtr root =  data->getValue().getRoot();
		if (root == NULL) return;

		ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);
		if (sofa::core::objectmodel::BaseNode * node = dynamic_cast<sofa::core::objectmodel::BaseNode *>(root.get()))
			addTreeObjects(node,width,false);
		ImGui::EndChildFrame();

		std::list<sofa::core::objectmodel::BaseObject *> deleteObject;

		for (auto it = m_viewer.begin(); it != m_viewer.end(); ++it)
		{
			if(!drawSofaObject(*it)) deleteObject.push_back(it->first);
		}
		for (auto it = deleteObject.begin(); it != deleteObject.end(); ++it)
		{
			std::unordered_map<sofa::core::objectmodel::BaseObject *, bool >::iterator f_it;
			if((f_it = m_viewer.find((*it)))!=m_viewer.end())
			{
				m_viewer.erase(f_it);
			}
		}
	}

	void addTreeObjects(sofa::core::objectmodel::BaseNode * node, float width, bool addTreeNode = true)
	{
		bool draw = true;
		if(addTreeNode)
			draw = ImGui::TreeNodeEx(node->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth);

		if (draw)
		{
			for (unsigned i = 0; i < node->getContext()->getObjects(sofa::core::objectmodel::Context::Local).size(); i++)
			{
				if (ImGui::Selectable(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]->getName().c_str(),false,ImGuiSelectableFlags_None|ImGuiSelectableFlags_AllowDoubleClick,ImVec2(width-5,ImGui::GetFontSize())))
				{
					sofa::core::objectmodel::BaseObject * sofaObject = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
					if(m_viewer.find(sofaObject) == m_viewer.end())
						m_viewer.insert(std::make_pair(sofaObject, true));
				}
			}

			for (unsigned i = 0; i < node->getChildren().size(); i++)
			{
				addTreeObjects(node->getChildren()[i],width);
			}

		}
		if(addTreeNode && draw)
			ImGui::TreePop();
	}

	bool drawSofaObject(std::pair<sofa::core::objectmodel::BaseObject * const, bool> & _pair)
	{
		if(!_pair.second) return false;

		ImGui::Begin(_pair.first->getName().c_str(), &(_pair.second));

		for(auto it = _pair.first->getDataFields().begin(); it!=_pair.first->getDataFields().end(); ++it)
		{
			if(ImGui::TreeNodeEx((*it)->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth))
			{
				char * inputChar;
				int inputSize = std::max(500,(int) ((*it)->getValueString().size())*2);
				inputChar = new char[inputSize];
				strcpy(inputChar,(*it)->getValueString().c_str());
                if(ImGui::InputText(" ",inputChar,inputSize))
				{
					(*it)->read(std::string(inputChar));
				}
				ImGui::TreePop();
			}
		}
        ImGui::SetCursorPosX(fmax(ImGui::GetCursorPosX(),ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x*0.5 - ImGui::CalcTextSize("Copy path").x*0.5));
        if(ImGui::Button("Copy path"))
            ImGui::SetClipboardText(_pair.first->getPathName().c_str());

		ImGui::End();

		return true;
	}


private:
	std::unordered_map<sofa::core::objectmodel::BaseObject *, bool > m_viewer;

};



}

