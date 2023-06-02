#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>

#include <assist/core/visual/FlowView.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/visual/custom_gui/CustomGUI/Utils.h>

#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/sofa/task/SofaBaseAnimate.h>
#include <assist/sofa/task/SofaSimulationLoader.h>


namespace assist::sofaplugin {

class SofaGui : public visual::BaseCustomGUI, public core::DataListener {
public:

    core::Params<std::string > d_sofaSimulationName;


    SofaGui()
    : d_sofaSimulationName(initParams(&d_sofaSimulationName,"sofaSimulationName","task name"))
    , m_simulation(NULL)
    {
        d_sofaSimulationName.addCallback([this](){findSimu();});
    }




    virtual void draw(visual::FlowView * fw) override
    {

        ImGui::BeginTabBar("SOFAGUITAB",ImGuiTabBarFlags_NoCloseWithMiddleMouseButton);




        if( m_simulation && m_simulation->getValue().getRoot())
        {
			SofaBaseAnimate * animate = NULL;
			if(ImGui::IsKeyReleased(ImGuiKey_Space))
			{
				if(animate || (animate = getAnimate()))
					animate->p_animate.setValue(!animate->p_animate.getValue());
			}

			if (ImGui::BeginTabItem("Root"))
            {



				std::stringstream ss;
				ss <<"Simulation time : "<<m_simulation->getValue().getRoot()->getTime()<<"s";
				ImGui::Text(ss.str().c_str());
				if(animate || (animate = getAnimate()))
				{
					if (ImGui::Button("Step"))
						animate->animate();

					ImGui::SameLine();
					if (animate->p_animate.getValue())
					{
						if (ImGui::Button("Pause"))
							animate->p_animate.setValue(false);
					}
					else
					{
						if (ImGui::Button("Animate"))
							animate->p_animate.setValue(true);
					}
					ImGui::SameLine();

					if (ImGui::Button("Reload"))
					{
						SofaSimulationLoader* loader = NULL;
						if(loader = getLoader())
							loader->d_reload.setValue(true);
					}
				}

				ImGui::BeginChildFrame(ImGui::GetID(this),ImGui::GetContentRegionAvail());
				sofa::simulation::Node::SPtr root =  m_simulation->getValue().getRoot();
				if (root == NULL) return;
				if (sofa::core::objectmodel::BaseNode * node = dynamic_cast<sofa::core::objectmodel::BaseNode *>(root.get()))
					addTreeObjects(fw,node,ImGui::GetContentRegionAvail().x,0,false);
				ImGui::EndChildFrame();
//            m_simulation->internalData().get_or_create<SofaVisualParamsWidget>(m_simulation->getValue().)

                ImGui::EndTabItem();
            }

            for(auto it = m_simulation->internalData().cbegin(); it != m_simulation->internalData().cend(); ++it)
            {
                if(it->second->getName() == "SofaSimulationViewer")
                {
                    if (ImGui::BeginTabItem("Visual"))
                    {
                        //TODO Weak but knid of the only solution if we want to get the access to this widget even when GL is not loaded
                        core::Params<std::map<std::string,bool> > * param = dynamic_cast<core::Params<std::map<std::string,bool> > *>(*(dynamic_cast<core::InternalDataContainer::InternalDataWithParams*>(it->second.get())->getParams().begin()));
                        auto data = param->internalData().get<visual::WidgetData>();
                        if (data) data->draw(ImGui::GetWindowContentRegionWidth(),-1);
                        else {
                            auto new_data = visual::WidgetFactory::getFactory()->create(param);
                            param->internalData().set<visual::WidgetData>(new_data);
                            new_data->draw(ImGui::GetWindowContentRegionWidth(),-1);
                        }
                        ImGui::EndTabItem();

                    }
                }
            }
        }
        else
        {
            parametrize();
        }


        ImGui::EndTabBar();




//
//        ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);

//        ImGui::EndChildFrame();

    }

//    virtual void notify_data_change(core::BaseDataContainer * ) override {};
    virtual void notify_data(core::TaskEvent::SPtr, core::BaseDataContainer * ) override {}

    virtual void notify_data_deleted(core::BaseDataContainer * ) override
    {
        m_simulation = NULL;
    }


    void findSimu()
    {
        m_simulation = dynamic_cast<core::DataNode<DataSofaSimulation>*>(core::utils::getObjectFromName(d_sofaSimulationName.getValue(),core::Context::getRootContext()->getData()));
        if(!m_simulation )
        {
			if( d_sofaSimulationName.getValue()!="")
			{
				std::cout << "ERROR sofa simulation : " << "no sofa simulation called "
						  << d_sofaSimulationName.getValue() << std::endl;
				d_sofaSimulationName.setValue("");
			}
        }
        else
        {
            m_simulation->addListener(this);

        }
    }


    virtual void parametrize() override
    {
        if (ImGui::TreeNode("name"))
        {
            auto data = d_name.internalData().get<visual::WidgetData>();

            if (data == NULL)
            {
                auto new_data = visual::WidgetFactory::getFactory()->create(&d_name);
                d_name.internalData().set<visual::WidgetData>(new_data);
                data = new_data;
            }

            data->draw(ImGui::GetWindowContentRegionWidth(), -1);

            ImGui::TreePop();
        }


        std::vector<std::string> ICVNames;
        auto & tasks = core::Context::getRootContext()->getData();
        core::DataNode<DataSofaSimulation>* test;
        for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
            if ((test = dynamic_cast<core::DataNode<DataSofaSimulation>*>(*it)))
                ICVNames.push_back(test->getName());
        }

        if(ICVNames.empty())
        {
            ImGui::TextWrapped("No sofa simulation available in the context.");
            return;

        }


        unsigned selected = 0;
        if(visual::ImGuiMainWindow::WindowFrame::comboSelection(ICVNames,selected,"Select simulation"))
            d_sofaSimulationName.setValue(ICVNames[selected]);

        if(!m_simulation & ICVNames.size()==1)
            d_sofaSimulationName.setValue(ICVNames[0]);

        return;
    }

    void addTreeObjects(visual::FlowView * fw, sofa::core::objectmodel::BaseNode * node, float width, int level = 0, bool addTreeNode = true)
    {
        bool draw = true;
        if(addTreeNode)
        {
            ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(fmax(width - ImGui::GetTreeNodeToLabelSpacing()*(level-1),0), ImGui::GetTextLineHeight()),
                    ImColor(80,100,120), ImGui::GetTextLineHeight() * 0.25f);

            draw = ImGui::TreeNodeEx(node->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth);

        }

        if (draw)
        {
            for (unsigned i = 0; i < node->getContext()->getObjects(sofa::core::objectmodel::Context::Local).size(); i++)
            {
                if (ImGui::Selectable(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]->getName().c_str(),false,ImGuiSelectableFlags_None|ImGuiSelectableFlags_AllowDoubleClick,ImVec2(width-5,ImGui::GetFontSize())))
                {
                    sofa::core::objectmodel::BaseObject * sofaObject = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
                    if( ! fw->getPopup(std::string("Sofa object : ") + sofaObject->getName()) )
                        fw->addPopUp(std::bind(&drawSofaObject, sofaObject),std::string("Sofa object : ") + sofaObject->getName());
                }
            }

            for (unsigned i = 0; i < node->getChildren().size(); i++)
            {
                addTreeObjects(fw,node->getChildren()[i],width,level+1);
            }

        }
        if(addTreeNode && draw)
            ImGui::TreePop();
    }

    static bool drawSofaObject(sofa::core::objectmodel::BaseObject * obj)
    {

        for(auto it = obj->getDataFields().begin(); it!=obj->getDataFields().end(); ++it)
        {
            if(ImGui::TreeNodeEx((*it)->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth))
            {
                char * inputChar;
                int inputSize = std::max(500,(int) ((*it)->getValueString().size())*2);
                inputChar = new char[inputSize];
                strcpy(inputChar,(*it)->getValueString().c_str());
                if(ImGui::InputText(" ",inputChar,inputSize));
                {
                    (*it)->read(std::string(inputChar));
                }
                ImGui::TreePop();
            }
        }
        ImGui::SetCursorPosX(fmax(ImGui::GetCursorPosX(),ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x*0.5 - ImGui::CalcTextSize("Copy path").x*0.5));
        if(ImGui::Button("Copy path"))
            ImGui::SetClipboardText(obj->getPathName().c_str());

        return true;
    }

	SofaBaseAnimate* getAnimate()
	{
		SofaBaseAnimate* animate = NULL;
		for(auto task : core::Context::getRootContext()->getTasks())
		{
			if(animate = dynamic_cast<SofaBaseAnimate*>(task))
			{
				if(dynamic_cast<core::DataNode<DataSofaSimulation>*>(animate->d_simulation.getLinked()) == m_simulation)
				{
					return animate;
				}
			}
		}
		return NULL;

	}

	SofaSimulationLoader* getLoader()
	{
		SofaSimulationLoader* loader = NULL;
		for(auto task : core::Context::getRootContext()->getTasks())
		{
			if(loader = dynamic_cast<SofaSimulationLoader*>(task))
			{
				if(dynamic_cast<core::DataNode<DataSofaSimulation>*>(loader->d_simulation.getLinked()) == m_simulation)
				{
					return loader;
				}
			}
		}
		return NULL;

	}

private:

    core::DataNode<DataSofaSimulation>* m_simulation;
//	float m_w;
//	std::unordered_map<core::BaseNode *, bool> m_manuallySelectedNodes; //No need for shared pointed because if there is no nodeEditor, the item cannot be deleted;
};

}

