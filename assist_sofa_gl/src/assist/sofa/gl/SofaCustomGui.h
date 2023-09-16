#pragma once

#include <assist/core/type/Vec.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLRenderingMenuFactory.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

class SofaCustomGui : public gl::LeftPaneGLMenu {
public:

    SofaCustomGui()
    : m_root(std::weak_ptr<core::DataNode<SofaRoot> >())
    {}

    virtual ~SofaCustomGui() {
        core::helper::Scheduler::removeScheduler(this);
    }

    void find_root() {
        m_root = std::weak_ptr<core::DataNode<SofaRoot> >();
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
                m_root = root;
                return;
            }
        }
    }

    void draw_menu(gl::GLRenderingFrame *) override {
        find_root();
        if(! m_root.lock()) {
            ImGui::Text("Cannot find sofaRoot");
            return;
        }


        bool animating = core::helper::Scheduler::hasSchedulingData(this);

        if (animating) {
            if (ImGui::Button("Stop")) {
                core::helper::Scheduler::removeScheduler(this);
            }
        } else {
            if (ImGui::Button("Animate")) {
                core::helper::Scheduler::addScheduler(this, "Animate", std::bind(&SofaCustomGui::step,this));
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Step")) {
            step();
        }

        internal_draw();
    }

    void step() {
        auto r = m_root.lock();
        if( ! r) return;
        sofa::simulation::Node::SPtr root = r->getValue().getRoot();
        if (root == NULL) return;

        sofa::simulation::getSimulation()->animate(root.get(),
                                                   root->getDt());
    }




    void internal_draw() {
        auto r = m_root.lock();
        if( ! r) return;

        sofa::simulation::Node::SPtr root = r->getValue().getRoot();
        if (root == NULL) return;

        double width = ImGui::GetContentRegionAvail().x;
        double height = ImGui::GetContentRegionAvail().y;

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
    std::weak_ptr<core::DataNode<SofaRoot> > m_root;
};

}
