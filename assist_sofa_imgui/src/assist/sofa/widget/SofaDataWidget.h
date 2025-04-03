#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/Params.h>
#include <imgui_internal.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

//this is the call that is shown when double click on sofa component
class SofaObjectTab : public visual::BaseWidget {
public:

    SofaObjectTab(sofa::core::objectmodel::BaseObject * w) : m_node(w) {}

    bool isValid() override { return true; }

    void draw(float w, float h) override {
        ImGui::BeginTabBar("TabSofa",ImGuiTabBarFlags_Reorderable);
//        for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
//            if (ImGui::BeginTabItem(it->second->name())) {
//                it->second->draw_menu();
//                ImGui::EndTabItem();
//            }
//        }
        double sizeY = ImGui::GetContentRegionAvail().y;
        std::cout << "SIZE Y= " << sizeY << std::endl;
        if (ImGui::BeginTabItem("Params")) {
            for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                double y = ImGui::GetCursorPosY();
                ImGui::Text((*it)->getName().c_str());
                ImGui::PushID(ImGuiID((long) (*it)));

                std::string val = (*it)->getValueString();
                if (ImGui::InputText("##datavalue", (char *) val.c_str(),val.size())) {
                    (*it)->read(val);
                }

                ImGui::PopID();
                ImGui::Separator();
            }
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }



protected:
    sofa::core::objectmodel::BaseObject * m_node;
};


class SofaVisualParamsWidget : public assist::visual::TBaseWidgetData<std::map<std::string,bool>> {
public:

    SofaVisualParamsWidget(core::Base::SPtr d)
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




//class SofaSimulationWidget : public assist::visual::TBaseWidgetData<SofaRoot::SofaRootAccessor> {
//public:

//    SofaSimulationWidget(core::Base::SPtr d)
//        : assist::visual::TBaseWidgetData<SofaRoot::SofaRootAccessor>(d) {}

//    void draw(float width, float height) override {
//        const SofaRoot::SofaRootAccessor * data = this->getValue();
//        if(data == NULL) return;

////		if(height>=0) //Il it is the node widget and not the left pane
////		{
////			ImGui::PushItemWidth(width);
////			ImGui::Text("Tree node view only available on left pane.");
////			ImGui::PopItemWidth();
////			return;
////		}

//        sofa::simulation::Node::SPtr root =  data->getRoot();
//		if (root == NULL) return;

//		ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);
//		if (sofa::core::objectmodel::BaseNode * node = dynamic_cast<sofa::core::objectmodel::BaseNode *>(root.get()))
//			addTreeObjects(node,width,false);
//		ImGui::EndChildFrame();

//		std::list<sofa::core::objectmodel::BaseObject *> deleteObject;

//		for (auto it = m_viewer.begin(); it != m_viewer.end(); ++it)
//		{
//			if(!drawSofaObject(*it)) deleteObject.push_back(it->first);
//		}
//		for (auto it = deleteObject.begin(); it != deleteObject.end(); ++it)
//		{
//			std::unordered_map<sofa::core::objectmodel::BaseObject *, bool >::iterator f_it;
//			if((f_it = m_viewer.find((*it)))!=m_viewer.end())
//			{
//				m_viewer.erase(f_it);
//			}
//		}
//	}

//	void addTreeObjects(sofa::core::objectmodel::BaseNode * node, float width, bool addTreeNode = true)
//	{
//		bool draw = true;
//		if(addTreeNode)
//			draw = ImGui::TreeNodeEx(node->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth);

//		if (draw)
//		{
//			for (unsigned i = 0; i < node->getContext()->getObjects(sofa::core::objectmodel::Context::Local).size(); i++)
//			{
//				if (ImGui::Selectable(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]->getName().c_str(),false,ImGuiSelectableFlags_None|ImGuiSelectableFlags_AllowDoubleClick,ImVec2(width-5,ImGui::GetFontSize())))
//				{
//					sofa::core::objectmodel::BaseObject * sofaObject = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
//					if(m_viewer.find(sofaObject) == m_viewer.end())
//						m_viewer.insert(std::make_pair(sofaObject, true));
//				}
//			}

//			for (unsigned i = 0; i < node->getChildren().size(); i++)
//			{
//				addTreeObjects(node->getChildren()[i],width);
//			}

//		}
//		if(addTreeNode && draw)
//			ImGui::TreePop();
//	}

//	bool drawSofaObject(std::pair<sofa::core::objectmodel::BaseObject * const, bool> & _pair)
//	{
//		if(!_pair.second) return false;

//		ImGui::Begin(_pair.first->getName().c_str(), &(_pair.second));

//		for(auto it = _pair.first->getDataFields().begin(); it!=_pair.first->getDataFields().end(); ++it)
//		{
//			if(ImGui::TreeNodeEx((*it)->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth))
//			{
//				char * inputChar;
//				int inputSize = std::max(500,(int) ((*it)->getValueString().size())*2);
//				inputChar = new char[inputSize];
//				strcpy(inputChar,(*it)->getValueString().c_str());
//                if(ImGui::InputText(" ",inputChar,inputSize))
//				{
//					(*it)->read(std::string(inputChar));
//				}
//				ImGui::TreePop();
//			}
//		}
//        ImGui::SetCursorPosX(fmax(ImGui::GetCursorPosX(),ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x*0.5 - ImGui::CalcTextSize("Copy path").x*0.5));
//        if(ImGui::Button("Copy path"))
//            ImGui::SetClipboardText(_pair.first->getPathName().c_str());

//		ImGui::End();

//		return true;
//	}


//private:
//	std::unordered_map<sofa::core::objectmodel::BaseObject *, bool > m_viewer;

//};




template<class VecDataTypes,class DataTypes, class T>
class SofaVecDataTypeWidget : public assist::visual::TBaseWidgetData<VecDataTypes> {
public:

    SofaVecDataTypeWidget(core::Base::SPtr d)
    : assist::visual::TBaseWidgetData<VecDataTypes>(d) {}

    void draw(float width, float height) override {
        const VecDataTypes * data = this->getValue();
        if(data == NULL) return;


        const unsigned C = DataTypes::size();

//        int size = data->size();
//        if (ImGui::InputInt("Size",&size)) {
//            if (size<0) size=0;

//            if (auto d = beginEdit<std::vector<core::Vec<C,T> > >()) {
//                d->resize(size);
//                endEdit();
//            }
//        }

        const auto & vec_data = (*data);
        if (vec_data.empty()) return;
        if (width<5) return;
        if (height<5) return;


        float column_width = (width-15)/C;
        if (column_width<10) return;

        ImGui::BeginTable((char*) this, C,
                          ImGuiTableFlags_SizingFixedSame |
                          ImGuiTableFlags_NoClip |
//                          ImGuiTableFlags_ScrollX |
                          ImGuiTableFlags_BordersInnerH |
                          ImGuiTableFlags_BordersOuterH |
                          ImGuiTableFlags_BordersInnerV |
                          ImGuiTableFlags_BordersOuterV,
                          ImVec2(width,height-15));

        for (unsigned i = 0; i < data->size(); ++i) {
            ImGui::TableNextRow();

            for (unsigned j = 0; j < C; ++j) {
                ImGui::TableSetColumnIndex(j);

                ImGui::PushID(&vec_data[i][j]);
                ImGui::PushItemWidth(column_width);

                if(std::is_same_v<double,T>) {
                    double v = vec_data[i][j];
                    if (ImGui::InputDouble("##v", (double *) &v,0.0,0.0,"%.6f",ImGuiInputTextFlags_EnterReturnsTrue)) {
                        if (auto d = this->beginEdit()) {
                            (*d)[i][j] = v;
                            this->endEdit();
                        }
                    }
                } else if(std::is_same_v<float,T>) {
                    float v = vec_data[i][j];
                    if(ImGui::InputFloat("##v", (float*)  &v,0.0,0.0,"%.6f",ImGuiInputTextFlags_EnterReturnsTrue)) {
                        if (auto d = this->beginEdit()) {
                            (*d)[i][j] = v;
                            this->endEdit();
                        }
                    }
                } else if(std::is_same_v<int,T> ) {
                    int v = vec_data[i][j];
                    if(ImGui::InputInt("##v", (int*) &v,0,0,ImGuiInputTextFlags_EnterReturnsTrue)) {
                        if (auto d = this->beginEdit()) {
                            (*d)[i][j] = v;
                            this->endEdit();
                        }
                    }
                } else if(std::is_same_v<unsigned,T> ) {
                    unsigned v = vec_data[i][j];
                    if(ImGui::InputScalar("##v", ImGuiDataType_U32, &v, NULL, NULL, "%u",ImGuiInputTextFlags_EnterReturnsTrue)) {
                        if (auto d = this->beginEdit()) {
                            (*d)[i][j] = v;
                            this->endEdit();
                        }
                    }
                }

                ImGui::PopItemWidth();
                ImGui::PopID();
            }
        }

        ImGui::EndTable();
    }

};

}

