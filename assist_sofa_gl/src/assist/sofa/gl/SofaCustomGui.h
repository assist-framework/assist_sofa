#pragma once

#include <assist/core/type/Vec.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLRenderingMenuFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/interaction/InteractionFactory.h>
#include <assist/sofa/gl/SofaObjectDrawer.h>

namespace assist::sofaplugin {

class SofaCustomGui : public gl::LeftPaneGLMenu {
public:

    SofaCustomGui()
    : m_root(std::weak_ptr<core::DataNode<SofaRoot> >())
    , m_height(400)
    , m_freq(0)
    {
        showVisualModels = true;
        showBehaviorModels = false;
        showInteractionForceFields = false;
        showForceFields = false;

        showCollisionModels = false;
        showBoundingCollisionModels = false;
        showMapping = false;
        showMappings = false;
        showMechanicalMappings = false;
        showAdvancedRendering = false;
        showWireFrame = false;
        showNormals = false;
    }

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

    void draw_menu(gl::GLRenderingFrame * frame) override {
//        ImGui::BeginTabBar("SofaTabBar",ImGuiTabBarFlags_Reorderable);

//        bool open_sofa = true;

//        if (ImGui::BeginTabItem("Simulation", &open_sofa)) {
//            drawSofaGUI();
//            ImGui::EndTabItem();
//        }

//        bool display_flag = true;
//        if (ImGui::BeginTabItem("Display Flags", &display_flag)) {
//            drawDisplayFlags(frame);
//            ImGui::EndTabItem();
//        }

//        ImGui::EndTabBar();

        find_root();


        ImGui::BeginChild("Animation", ImVec2(0, 85),true);
        bool animating = core::helper::Scheduler::hasSchedulingData(this);

        ImGui::Text("Scheduler FPS = %d",core::helper::Scheduler::getFPS());

        if (ImGui::InputDouble("Freq",&m_freq)) {
            if (animating) {
                core::helper::Scheduler::getSchedulingData(this)->m_desiredEllapsedTime = m_freq;
            }
        }

        if (animating) {
            if (ImGui::Button("Stop")) {
                core::helper::Scheduler::removeScheduler(this);
            }
        } else {
            if (ImGui::Button("Animate")) {
                core::helper::Scheduler::addScheduler(this, "Animate", std::bind(&SofaCustomGui::step,this),m_freq);
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Step")) {
            step();
        }

        ImGui::PushItemWidth(ImGui::CalcTextSize("Interaction").x * 1.5);
        unsigned item_current_idx_interaction = frame->d_interaction.getValue().getSelectedIndex();

        bool hasSelected_interaction = visual::comboSelection(gl::InteractionFactory::getRegisteredKeys(),item_current_idx_interaction,std::string("Interaction type"));
        if(hasSelected_interaction && (frame->d_interaction.getValue().getSelectedIndex() != item_current_idx_interaction))
        {
            frame->d_interaction.beginEdit().setSelectedIndex(item_current_idx_interaction);
            frame->d_interaction.endEdit();
            frame->getContext()->update();
        }

        ImGui::PopItemWidth();

        ImGui::EndChild();

        visual::Splitter("##Selection_Splitter", false, 4.0f, &m_height, &m_bottom_height, 200.0f, 100.0f);
        m_bottom_height=ImGui::GetContentRegionAvail().y - m_height;
        ImGui::BeginChild("Simulation", ImVec2(0, m_height),false);
            drawSofaGUI();
        ImGui::EndChild();

        ImGui::BeginChild("Display Flags", ImVec2(0, m_bottom_height),false);
            drawDisplayFlags(frame);
        ImGui::EndChild();
    }

    inline void updateFlags(gl::GLRenderingFrame * frame, const char * str, bool * flag) {
        if (ImGui::Checkbox(str,flag)) {
            for (auto it=frame->getContext()->getVisualModelFromContext().cbegin();it!=frame->getContext()->getVisualModelFromContext().cend();it++) {
                if (SofaObjectDrawer * sofa = dynamic_cast<SofaObjectDrawer*>(*it)) {
                    sofa->d_visualParams.beginEdit()[str] = *flag;
                    sofa->d_visualParams.endEdit();
                }
            }
        }
    }

    void drawDisplayFlags(gl::GLRenderingFrame * frame) {
        updateFlags(frame,"showVisualModels",&showVisualModels);
        updateFlags(frame,"showBehaviorModels",&showBehaviorModels);
        updateFlags(frame,"showInteractionForceFields",&showInteractionForceFields);
        updateFlags(frame,"showForceFields",&showForceFields);
        updateFlags(frame,"showCollisionModels",&showCollisionModels);
        updateFlags(frame,"showBoundingCollisionModels",&showBoundingCollisionModels);
        updateFlags(frame,"showMapping",&showMapping);
        updateFlags(frame,"showMappings",&showMappings);
        updateFlags(frame,"showMechanicalMappings",&showMechanicalMappings);
        updateFlags(frame,"showAdvancedRendering",&showAdvancedRendering);
        updateFlags(frame,"showWireFrame",&showWireFrame);
        updateFlags(frame,"showNormals",&showNormals);
    }

    void drawSofaGUI() {
        auto r = m_root.lock();
        if( ! r) {
            ImGui::Text("Cannot find sofaRoot");
            return;
        }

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

    void step() {
        auto r = m_root.lock();
        if( ! r) return;
        sofa::simulation::Node::SPtr root = r->getValue().getRoot();
        if (root == NULL) return;

        sofa::simulation::getSimulation()->animate(root.get(),
                                                   root->getDt());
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
    float m_height,m_bottom_height;

    bool showVisualModels;
    bool showBehaviorModels;
    bool showInteractionForceFields;
    bool showForceFields;

    bool showCollisionModels;
    bool showBoundingCollisionModels;
    bool showMapping;
    bool showMappings;
    bool showMechanicalMappings;
    bool showAdvancedRendering;
    bool showWireFrame;
    bool showNormals;

    double m_freq;
};

}
