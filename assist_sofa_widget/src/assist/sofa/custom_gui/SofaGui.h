#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>

#include <assist/core/visual/Utils.h>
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

class SofaGui : public visual::BaseCustomGUI
//        , public core::DataListener
{
public:

    core::Params<std::string > d_sofaSimulationName;


    SofaGui()
    : d_sofaSimulationName(initParams(&d_sofaSimulationName,"sofaSimulationName","task name"))
    {
        d_sofaSimulationName.addCallback([this](){findSimu();});
    }




    virtual void draw() override
    {
        auto simulation = m_simulation.lock();
        if (!simulation) return;


        ImGui::BeginTabBar("SOFAGUITAB",ImGuiTabBarFlags_NoCloseWithMiddleMouseButton);




        if(simulation->getValue().getRoot())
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
                ss <<"Simulation time : "<<simulation->getValue().getRoot()->getTime()<<"s";
                ImGui::Text("%s",ss.str().c_str());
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
                        if((loader = getLoader()))
							loader->d_reload.setValue(true);
					}
				}

				ImGui::BeginChildFrame(ImGui::GetID(this),ImGui::GetContentRegionAvail());
                sofa::simulation::Node::SPtr root =  simulation->getValue().getRoot();
				if (root == NULL) return;
				if (sofa::core::objectmodel::BaseNode * node = dynamic_cast<sofa::core::objectmodel::BaseNode *>(root.get()))
					addTreeObjects(node,ImGui::GetContentRegionAvail().x,0,false);
				ImGui::EndChildFrame();
//            m_simulation->internalData().get_or_create<SofaVisualParamsWidget>(m_simulation->getValue().)

                ImGui::EndTabItem();
            }

            for(auto it = simulation->internalData().cbegin(); it != simulation->internalData().cend(); ++it)
            {
                if(it->second->getName() == "SofaSimulationViewer")
                {
                    if (ImGui::BeginTabItem("Visual"))
                    {
                        //TODO Weak but knid of the only solution if we want to get the access to this widget even when GL is not loaded
                        core::Params<std::map<std::string,bool> > ::WPtr param = std::dynamic_pointer_cast<core::Params<std::map<std::string,bool> > >(*dynamic_cast<core::InternalDataContainer::InternalDataWithParams*>(it->second.get())->getParams().begin());
//                        core::Params<std::map<std::string,bool> > ::WPtr param = (dynamic_cast<core::InternalDataContainer::InternalDataWithParams*>(it->second.get())->getParams().begin())->get();
						auto sptr = param.lock();
						auto data = sptr->internalData().get<visual::WidgetData>();
                        if (data) data->draw(ImGui::GetWindowContentRegionWidth(),-1);
                        else {
                            auto new_data = visual::WidgetFactory::getFactory()->create(param);
							sptr->internalData().set<visual::WidgetData>(new_data);
                            new_data->draw(ImGui::GetWindowContentRegionWidth(),-1);
                        }
                        ImGui::EndTabItem();

                    }
                }
            }
        }
        else
        {
            visual::parametrize(simulation);
        }


        ImGui::EndTabBar();
        simulation->internalData().get_or_create<visual::TemporaryPopUpContainer>()->doCycle();



//
//        ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);

//        ImGui::EndChildFrame();

    }

    void findSimu()
    {
        auto simulation = m_simulation.lock();
        if (!simulation) return;

        m_simulation = std::dynamic_pointer_cast<core::DataNode<DataSofaSimulation>>(core::Context::getRootContext()->getGlobalData(d_sofaSimulationName.getValue()).lock());
        if(!simulation)
        {
			if( d_sofaSimulationName.getValue()!="")
			{
				std::cout << "ERROR sofa simulation : " << "no sofa simulation called "
						  << d_sofaSimulationName.getValue() << std::endl;
				d_sofaSimulationName.setValue("");
			}
        }
    }

//	//TODO
//    virtual void notify_data(core::TaskEvent::SPtr& ) {}

//	//TODO
//    virtual void notify_data_deleted(core::BaseDataContainer * ) {}

    virtual void parametrize()
    {
        auto simulation = m_simulation.lock();
        if (!simulation) return;

        std::vector<std::string> ICVNames;
        auto & tasks = core::Context::getRootContext()->getDatas();
        core::DataNode<DataSofaSimulation>* test;
        for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
            if ((test = dynamic_cast<core::DataNode<DataSofaSimulation>*>(it->get())))
                ICVNames.push_back(test->getName());
        }

        if(ICVNames.empty())
        {
            ImGui::TextWrapped("No sofa simulation available in the context.");
            return;

        }


        unsigned selected = 0;
        if(visual::comboSelection(ICVNames,selected,"Select simulation"))
            d_sofaSimulationName.setValue(ICVNames[selected]);

        if(!simulation && ICVNames.size()==1)
            d_sofaSimulationName.setValue(ICVNames[0]);

        return;
    }

    void addTreeObjects( sofa::core::objectmodel::BaseNode * node, float width, int level = 0, bool addTreeNode = true)
    {
        auto simulation = m_simulation.lock();
        if (!simulation) return;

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
                    simulation->internalData().get_or_create<visual::TemporaryPopUpContainer>()->addPopup(std::bind(&drawSofaObject, sofaObject),std::string("Sofa object : ") + sofaObject->getName());
                }
            }

            for (unsigned i = 0; i < node->getChildren().size(); i++)
            {
                addTreeObjects(node->getChildren()[i],width,level+1);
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
                if(ImGui::InputText(" ",inputChar,inputSize))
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
        auto simulation = m_simulation.lock();
        if (!simulation) return NULL;

		SofaBaseAnimate* animate = NULL;
        for(auto & task : core::Context::getRootContext()->getTasks())
		{
            if((animate = dynamic_cast<SofaBaseAnimate*>(task.get())))
			{
                if(dynamic_cast<core::DataNode<DataSofaSimulation>*>(animate->d_simulation.getLinked()) == simulation.get())
				{
					return animate;
				}
			}
		}
		return NULL;

	}

	SofaSimulationLoader* getLoader()
    {
        auto simulation = m_simulation.lock();
        if (!simulation) return NULL;

        SofaSimulationLoader* loader = NULL;
		for(auto task : core::Context::getRootContext()->getTasks())
		{
            if((loader = dynamic_cast<SofaSimulationLoader*>(task.get())))
			{
                if(dynamic_cast<core::DataNode<DataSofaSimulation>*>(loader->d_simulation.getLinked()) == simulation.get())
				{
					return loader;
				}
			}
		}
		return NULL;

	}

private:

    std::weak_ptr<core::DataNode<DataSofaSimulation> > m_simulation;
//	float m_w;
//	std::unordered_map<core::BaseNode *, bool> m_manuallySelectedNodes; //No need for shared pointed because if there is no nodeEditor, the item cannot be deleted;
};

}

