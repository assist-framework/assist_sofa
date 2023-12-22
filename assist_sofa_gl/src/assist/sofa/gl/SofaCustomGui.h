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
#include <assist/sofaplugin/SofaAnimate.h>

namespace assist::sofaplugin {

class SofaCustomGui : public gl::LeftPaneGLMenu {
public:

    SofaCustomGui()
    : m_height(400)
    {
        showAll = true;
        showVisual = true;
        showVisualModels = true;
        showBehavior = false;
        showBehaviorModels = false;
        showForceFields = false;
        showInteractionForceFields = false;

        showCollision = false;
        showCollisionModels = false;
        showBoundingCollisionModels = false;
        showDetectionOutputs = false;
        showMapping = false;
        showMappings = false;
        showMechanicalMappings = false;
        showOptions = false;
        showAdvancedRendering = false;
        showWireFrame = false;
        showNormals = false;

        m_clicked = std::weak_ptr<SofaObject>();
        m_open_popup = false;
        m_menu_displayed = false;
    }

    virtual ~SofaCustomGui() {
        core::helper::Scheduler::removeScheduler(this);
    }



    void draw_menu(gl::GLRenderingFrame * frame) override {
        ImGui::BeginChild("Animation", ImVec2(0, 85),true);

        ImGui::Text("Scheduler FPS = %d",core::helper::Scheduler::getFPS());

        if (ImGui::Button("Animate")) {
            animate();
        }
        ImGui::SameLine();
        if (ImGui::Button("Stop")) {
            stop();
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
        ImGui::PushID(flag);
        if (ImGui::Checkbox(str,flag)) {
            for (auto it=frame->getContext()->getVisualModelFromContext().cbegin();it!=frame->getContext()->getVisualModelFromContext().cend();it++) {
                if (SofaObjectDrawer::SPtr sofa = std::dynamic_pointer_cast<SofaObjectDrawer>(*it)) {
                    sofa->d_visualParams.beginEdit()[str] = *flag;
                    sofa->d_visualParams.endEdit();
                }
            }
        }
        ImGui::PopID();
    }

    void drawDisplayFlags(gl::GLRenderingFrame * frame) {
        updateFlags(frame,"showAll",&showAll);
        updateFlags(frame,"showVisual",&showVisual);
        updateFlags(frame,"showVisualModels",&showVisualModels);
        updateFlags(frame,"showBehavior",&showBehavior);
        updateFlags(frame,"showBehaviorModels",&showBehaviorModels);
        updateFlags(frame,"showForceFields",&showForceFields);
        updateFlags(frame,"showInteractionForceFields",&showInteractionForceFields);
        updateFlags(frame,"showCollision",&showCollision);
        updateFlags(frame,"showCollisionModels",&showCollisionModels);
        updateFlags(frame,"showBoundingCollisionModels",&showBoundingCollisionModels);
        updateFlags(frame,"showDetectionOutputs",&showDetectionOutputs);
        updateFlags(frame,"showMapping",&showMapping);
        updateFlags(frame,"showMappings",&showMappings);
        updateFlags(frame,"showMechanicalMappings",&showMechanicalMappings);
        updateFlags(frame,"showOptions",&showOptions);
        updateFlags(frame,"showAdvancedRendering",&showAdvancedRendering);
        updateFlags(frame,"showWireFrame",&showWireFrame);
        updateFlags(frame,"showNormals",&showNormals);
    }

    void drawSofaGUI() {
        double width = ImGui::GetContentRegionAvail().x;
        double height = ImGui::GetContentRegionAvail().y;

        ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (std::shared_ptr<core::DataNode<SofaRoot>> root = std::dynamic_pointer_cast<core::DataNode<SofaRoot>>(*it)) {
                addTreeObjects(root->getValue().getSofaObject().get(),width,false);
            }
        }
        ImGui::EndChildFrame();

        if (m_open_popup) {
            ImGui::OpenPopup("AddWidgetSofa");
        }


        m_open_popup = false;

        SofaObject::SPtr sofa = m_clicked.lock();
        if (sofa!=NULL && m_menu_displayed && ImGui::BeginPopup("AddWidgetSofa")) {
            auto w = visual::MenuNodeFactory::draw_as_tree(sofa);
            if (w!=NULL) m_popup_widget.push_back(w);
            ImGui::EndPopup();
        } else m_menu_displayed = false;

        showPopup();

//        std::list<sofa::core::objectmodel::BaseObject *> deleteObject;

//        for (auto it = m_viewer.begin(); it != m_viewer.end(); ++it)
//        {
//            if(!drawSofaObject(*it)) deleteObject.push_back(it->first);
//        }
//        for (auto it = deleteObject.begin(); it != deleteObject.end(); ++it)
//        {
//            std::unordered_map<sofa::core::objectmodel::BaseObject *, bool >::iterator f_it;
//            if((f_it = m_viewer.find((*it)))!=m_viewer.end())
//            {
//                m_viewer.erase(f_it);
//            }
//        }
    }

    void animate() {
        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
                a->animate();
            }
        }
    }

    void stop() {
        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
                a->stop();
            }
        }
    }

    void step() {
        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
                a->step();
            }
        }
    }

    void addTreeObjects(sofa::core::objectmodel::BaseNode * node, float width, bool addTreeNode = true)
    {
        bool draw = true;
        if(addTreeNode)
            draw = ImGui::TreeNodeEx(node->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth);

        if (draw) {
            for (unsigned i = 0; i < node->getContext()->getObjects(sofa::core::objectmodel::Context::Local).size(); i++)
            {
                if (ImGui::Selectable(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]->getName().c_str(),false,ImGuiSelectableFlags_None|ImGuiSelectableFlags_AllowDoubleClick,ImVec2(width-5,ImGui::GetFontSize())))
                {
//                    if (ImGui::GetIO().MouseClicked[1]) {
                        m_clicked = findSofaObject(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]);
                        m_open_popup=true;
                        m_menu_displayed=true;
//                    }
//                    sofa::core::objectmodel::BaseObject * sofaObject = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
//                    if(m_viewer.find(sofaObject) == m_viewer.end())
//                        m_viewer.insert(std::make_pair(sofaObject, true));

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

    SofaObject::SPtr findSofaObject(sofa::core::objectmodel::BaseObject * sofa) {
        assist::core::Context::getRootContext()->allocate_fast_access<SofaObject>();

        auto sofa_objects = assist::core::Context::getRootContext()->getFastAccess<SofaObject>()->get();
        for (auto it=sofa_objects.cbegin();it!=sofa_objects.cend();it++) {
            if ((*it)->getSofaObject() == sofa) {
                return *it;
            }
        }

        return NULL;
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

    void showPopup() {
        std::vector<unsigned> toErase;

        for (unsigned it=0;it<m_popup_widget.size();it++) {
            if (! m_popup_widget[it]->isValid()) {
                toErase.push_back(it);
                continue;
            }

            bool open = true;
            if (ImGui::Begin(m_popup_widget[it]->getPathName().c_str(), &open)) {
                m_popup_widget[it]->draw_widget(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
            }
            ImGui::End();

            if (!open) toErase.push_back(it);
        }

        for (int i=toErase.size()-1;i>=0;i--) m_popup_widget.erase(m_popup_widget.begin()+toErase[i]);
    }

private:
//    std::unordered_map<sofa::core::objectmodel::BaseObject *, bool > m_viewer;
    std::weak_ptr<SofaObject> m_clicked;
    bool m_open_popup,m_menu_displayed;

    float m_height,m_bottom_height;

    bool showAll;
    bool showVisual;
    bool showVisualModels;
    bool showBehavior;
    bool showBehaviorModels;
    bool showForceFields;
    bool showInteractionForceFields;
    bool showCollision;
    bool showCollisionModels;
    bool showBoundingCollisionModels;
    bool showDetectionOutputs;
    bool showMapping;
    bool showMappings;
    bool showMechanicalMappings;
    bool showOptions;
    bool showAdvancedRendering;
    bool showWireFrame;
    bool showNormals;

    std::vector<visual::BaseWidgetData::SPtr> m_popup_widget;
};

}
