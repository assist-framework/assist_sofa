#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/nodes/DataNode.h>
#include <imgui_internal.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/core/model/internaldata/InternalDataSaveStatus.h>

namespace assist::sofaplugin {

class SofaParamsWrapperWidget : public core::BaseParams {
public:
    typedef std::shared_ptr<SofaParamsWrapperWidget> SPtr;

    SofaParamsWrapperWidget(sofa::core::objectmodel::BaseData * d)
    : m_sofa_data(d)
    , m_internalData(this)
    {}

    virtual ~SofaParamsWrapperWidget() {}

    const std::string & getHelp() const override { return m_sofa_data->getHelp(); }

    const std::string & getName() const override { return m_sofa_data->getName(); }

    std::string getValueString() const override { return m_sofa_data->getValueString(); }

    void setValueString(const char * str) override { m_sofa_data->read(str); }

    const void * getValueVoid() const override { return (const void*) m_sofa_data->getValueVoidPtr(); }

    void * beginEditVoid() override { return m_sofa_data->beginEditVoidPtr(); }

    long getNbModification() const override { return m_nmodifs; }

    const std::type_info& getTypeInfo() const { return *m_sofa_data->getValueTypeInfo()->type_info(); }

    void endEdit() override { m_sofa_data->endEditVoidPtr(); }

    std::string getDefaultValueString() const override { return m_sofa_data->getDefaultValueString(); }

    core::InternalDataContainer & internalData() { return m_internalData; }

    void copyVoidValueFromData(BaseParams * data) override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        data->copyVoidValueToData(this);
    }

    void copyVoidValueToData(BaseParams * data) const override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        data->copyVoidValueFromData((core::BaseDataContainer *) this);
    }

private:
    sofa::core::objectmodel::BaseData * m_sofa_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
};


class SofaDataWidget : public core::InternalData {
public:

    void draw_sofa(sofa::core::objectmodel::BaseData * d) {
        ImGuiID id = (size_t) (long) d;

//        //height at last draw
//        double height = 0;
//        auto it_h = m_wrapper_height.find(d);
//        if (it_h != m_wrapper_height.cend()) height = it_h->second;

        ImGui::BeginChild(id,ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border|ImGuiChildFlags_FrameStyle|ImGuiChildFlags_ResizeY);

        bool show_widget = false;
        ImGui::PushItemWidth(10);
        if (ImGui::TreeNodeEx("",0)) {
            show_widget = true;
        }
        ImGui::PopItemWidth();
        ImGui::SameLine();

        auto assist = sofaplugin::toAssist(d);
        auto save = assist->internalData().get<core::SaveStatus>();
        if(save == NULL) save = assist->internalData().create<core::SaveStatus,core::DefaultLoadedSaveStatus>();

//        unsigned mode;
//        auto it = m_mode.find(d);
//        if (it == m_mode.cend()) {
//            if (save) {
//                m_mode[d] = 2;
//                mode=0;
//            } else {
//                m_mode[d] = 0;
//                mode=0;
//            }
//        } else mode = it->second;
//        if (mode == 0) m_mode[d] = 1;
//                    if (mode == 1) {
//                        if (save) m_mode[d] = 2;
//                        else m_mode[d] = 0;
//                    } else m_mode[d] = 0


        if (save->mode() == 0) ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(255,0,0,255)) ;
        else if (save->mode() == 1) ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0,255,0,255)) ;
        else ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(255,255,0,255)) ;

        if (ImGui::Button(d->getName().c_str())) {
            save->change_mode();
        }

        ImGui::PopStyleColor() ;


        ImGui::Separator();

        if (show_widget) {
            auto widget = getWidget(d);
            if (widget) {

                widget->draw_widget(0,0);
//                m_wrapper_height[d] = ImGui::GetCursorPosY()-p;
            }

            ImGui::TreePop(); // for the hidden tree push above
        }


        ImGui::EndChild();
    }

    visual::BaseWidget::SPtr getWidget(sofa::core::objectmodel::BaseData * d) {
        auto it = m_wrapper.find(d);
        if (it == m_wrapper.cend()) {
            SofaParamsWrapperWidget::SPtr data_wrapper(new SofaParamsWrapperWidget(d));
            m_wrapper[d] = data_wrapper;
            auto widget = visual::WidgetFactory::getFactory()->create(data_wrapper);
            if (widget != NULL) {
                data_wrapper->internalData().set<visual::BaseWidget>(widget);
                return widget;
            } else {
                auto widget = visual::BaseWidget::SPtr(new visual::GenericDataWidget(data_wrapper));
                data_wrapper->internalData().set<visual::BaseWidget>(widget);
                return widget;
            }
        } else {
            return it->second->internalData().get<visual::BaseWidget>();
        }
        return NULL;
    }

protected:
    std::map<sofa::core::objectmodel::BaseData *,SofaParamsWrapperWidget::SPtr> m_wrapper;
    std::map<sofa::core::objectmodel::BaseData *,unsigned> m_mode;
};

//this is the call that is shown when double click on sofa component
class SofaObjectTab : public visual::BaseWidget {
public:

    SofaObjectTab(sofaplugin::BaseAssistSofaObject * w) : m_node(w) {}

    bool isValid() override { return true; }

    void draw(float w, float /*h*/) override {
//        ImGui::BeginTabBar("TabSofa",ImGuiTabBarFlags_Reorderable);

//        double sizeY = ImGui::GetContentRegionAvail().y;
//        std::cout << "SIZE Y= " << sizeY << std::endl;

//        if (ImGui::BeginTabItem("Params")) {
        auto data_widget = m_node->internalData().get_or_create<SofaDataWidget>();

        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
//            ImGui::PushID(ImGuiID((long) (*it)));

//            if (ImGui::TreeNode("##Treesofa","%s",(*it)->getName().c_str())) {
//                auto widget = data_widget->getWidget(*it);
//                if (widget) widget->draw_widget(w,100);
//                ImGui::TreePop();
//            }
//            ImGui::PopID();
            data_widget->draw_sofa(*it);
//            ImGui::Separator();
        }
//            ImGui::EndTabItem();
//        }

//        ImGui::EndTabBar();
    }


protected:
    sofaplugin::BaseAssistSofaObject * m_node;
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

    void draw(float /*width*/, float height) override {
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

//        float column_width = (ImGui::GetContentRegionAvail().x-15)/C;
//        if (column_width<10) return;

        if (ImGui::BeginTable((char*) this, C,
                          ImGuiTableFlags_SizingStretchSame |
                          ImGuiTableFlags_NoClip |
//                          ImGuiTableFlags_ScrollX |
                          ImGuiTableFlags_BordersInnerH |
                          ImGuiTableFlags_BordersOuterH |
                          ImGuiTableFlags_BordersInnerV |
                          ImGuiTableFlags_BordersOuterV)) {

            for (unsigned i = 0; i < data->size(); ++i) {
                ImGui::TableNextRow();

                for (unsigned j = 0; j < C; ++j) {
                    ImGui::TableSetColumnIndex(j);

                    ImGui::PushID(&vec_data[i][j]);
//                    ImGui::PushItemWidth(column_width);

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

//                    ImGui::PopItemWidth();
                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }
    }

};

}

