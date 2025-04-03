#pragma once

#include <assist/core/type/Vec.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/interaction/InteractionFactory.h>
#include <assist/sofa/gl/SofaObjectDrawer.h>
#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/sofa/widget/SofaDataWidget.h>

namespace assist::sofaplugin {

class SofaCustomGui : public gl::BaseMenuGL {
public:

    SofaCustomGui()
    : m_height(400)
    {
//        m_clicked = std::weak_ptr<SofaObject>();
//        m_open_popup = false;
//        m_menu_displayed = false;
    }

    const char * name() const override { return "Sofa"; }

    virtual ~SofaCustomGui() {
        core::helper::Scheduler::removeScheduler(this);
    }

    void init() override {

        auto sofa = getGLRenderingFrame()->getDisplayFlag().get_or_create<SofaDisplayFlag>();
        sofa->setFlag("showAll",true);
        sofa->setFlag("showVisual",true);
        sofa->setFlag("showVisualModels",true);

//        showAll = true;
//        showVisual = true;
//        showVisualModels = true;
//        showBehavior = false;
//        showBehaviorModels = false;
//        showForceFields = false;
//        showInteractionForceFields = false;

//        showCollision = false;
//        showCollisionModels = false;
//        showBoundingCollisionModels = false;
//        showDetectionOutputs = false;
//        showMapping = false;
//        showMappings = false;
//        showMechanicalMappings = false;
//        showOptions = false;
//        showAdvancedRendering = false;
//        showWireFrame = false;
//        showNormals = false;
    }

    void draw_menu() override {
        ImGui::BeginChild("Animation", ImVec2(0, 85),true);


        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
                sofa::simulation::Node * node = root->getRoot();
                if (core::helper::Scheduler::hasSchedulingData(node)) {
                    auto data = assist::core::helper::Scheduler::getSchedulingData(node);

                    if (ImGui::Button("Stop")) {
                        core::helper::Scheduler::removeScheduler(node);
                    }
                    ImGui::SameLine();
                    ImGui::Text("Sofa FPS = %u",data->m_fps);
                } else {
                    if (ImGui::Button("Animate")) {
                        core::helper::Scheduler::addScheduler(node, "SofaAnimate", [node](){
                            sofa::simulation::node::animate(node,node->getDt());
                        }, 0);
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Step")) {
                        sofa::simulation::node::animate(node,node->getDt());
                    }
                }
//                ImGui::SameLine();
            }
        }



//        ImGui::PushItemWidth(ImGui::CalcTextSize("Interaction").x * 1.5);
//        unsigned item_current_idx_interaction = frame->d_interaction.getValue().getSelectedIndex();

//        bool hasSelected_interaction = visual::comboSelection(gl::InteractionFactory::getRegisteredKeys(),item_current_idx_interaction,std::string("Interaction type"));
//        if(hasSelected_interaction && (frame->d_interaction.getValue().getSelectedIndex() != item_current_idx_interaction))
//        {
//            frame->d_interaction.beginEdit().setSelectedIndex(item_current_idx_interaction);
//            frame->d_interaction.endEdit();
//            frame->getContext()->update();
//        }

//        ImGui::PopItemWidth();

        ImGui::EndChild();

        visual::Splitter("##Selection_Splitter", false, 4.0f, &m_height, &m_bottom_height, 200.0f, 100.0f);
        m_bottom_height=ImGui::GetContentRegionAvail().y - m_height;
        ImGui::BeginChild("Simulation", ImVec2(0, m_height),false);
            drawSofaGUI();
        ImGui::EndChild();

        ImGui::BeginChild("Display Flags", ImVec2(0, m_bottom_height),false);
            drawDisplayFlags();
        ImGui::EndChild();
    }

    inline void updateFlags(SofaDisplayFlag * flag, const char * str) {
        ImGui::PushID(flag);

        bool f = flag->getFlag(str);
        if (ImGui::Checkbox(str,&f)) {
            flag->setFlag(str,f);
        }
        ImGui::PopID();
    }

    void drawDisplayFlags() {
        auto flags = getGLRenderingFrame()->getDisplayFlag();
        auto sofa_flag = flags.get_or_create<SofaDisplayFlag>().get();

        updateFlags(sofa_flag,"showAll");
        updateFlags(sofa_flag,"showVisual");
        updateFlags(sofa_flag,"showVisualModels");
        updateFlags(sofa_flag,"showBehavior");
        updateFlags(sofa_flag,"showBehaviorModels");
        updateFlags(sofa_flag,"showForceFields");
        updateFlags(sofa_flag,"showInteractionForceFields");
        updateFlags(sofa_flag,"showCollision");
        updateFlags(sofa_flag,"showCollisionModels");
        updateFlags(sofa_flag,"showBoundingCollisionModels");
        updateFlags(sofa_flag,"showDetectionOutputs");
        updateFlags(sofa_flag,"showMapping");
        updateFlags(sofa_flag,"showMappings");
        updateFlags(sofa_flag,"showMechanicalMappings");
        updateFlags(sofa_flag,"showOptions");
        updateFlags(sofa_flag,"showAdvancedRendering");
        updateFlags(sofa_flag,"showWireFrame");
        updateFlags(sofa_flag,"showNormals");
    }

    void drawSofaGUI() {
        double width = ImGui::GetContentRegionAvail().x;
        double height = ImGui::GetContentRegionAvail().y;

        ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);
        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
                addTreeObjects(root->getSofaObject(),width,false);
            }
        }
        ImGui::EndChildFrame();

//        if (m_open_popup) {
//            ImGui::OpenPopup("AddWidgetSofa");
//        }

//        m_open_popup = false;

//        SofaObject::SPtr sofa = m_clicked.lock();
//        if (sofa!=NULL && m_menu_displayed && ImGui::BeginPopup("AddWidgetSofa")) {
//            // visual::ActionMenuFactory::draw_as_tree(sofa);
//            ImGui::EndPopup();
//        } else m_menu_displayed = false;
    }

//    void animate() {
////        for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
////            if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
////                a->animate();
////            }
////        }
//    }

//    void stop() {
//        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
//            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
//                a->stop();
//            }
//        }
//    }

//    void step() {
//        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
//            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
//                a->step();
//            }
//        }
//    }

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

                    auto sofa_obj = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
                    visual::BaseWidget::SPtr sofaw(new sofaplugin::SofaObjectTab(sofa_obj));
                    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
                    if (mw) mw->addPopupWidget(sofaw,sofa_obj->getPathName());

//                    if (ImGui::GetIO().MouseClicked[1]) {
//                        m_clicked = findSofaObject(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]);
//                        m_open_popup=true;
//                        m_menu_displayed=true;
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

//    SofaObject::SPtr findSofaObject(sofa::core::objectmodel::BaseObject * sofa) {
//        assist::core::Context::getRootContext()->allocate_fast_access<SofaObject>();

//        auto sofa_objects = assist::core::Context::getRootContext()->getFastAccess<SofaObject>()->get();
//        for (auto it=sofa_objects.cbegin();it!=sofa_objects.cend();it++) {
//            if ((*it)->getSofaObject() == sofa) {
//                return *it;
//            }
//        }

//        return NULL;
//    }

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

    void loadFromXml(core::helper::TreeElement::SPtr sofa_menu) override {
        if (sofa_menu->Attribute("flags")) {
            auto flags = getGLRenderingFrame()->getDisplayFlag();
            auto sofa_flag = flags.get_or_create<SofaDisplayFlag>().get();

            std::string flag;
            sofa_menu->getAttribute("flags",flag);

            std::stringstream ss_flags(flag);
            ss_flags >> *sofa_flag;
        }

        if (sofa_menu->Attribute("height")) {
            sofa_menu->getAttribute("height",m_height);
        }
    }

    void saveToXml(core::helper::TreeElement::SPtr menu) override {
        auto sofa_menu = core::helper::TreeElement::create("SofaCustomGui");
        std::stringstream ss_flags;

        auto flags = getGLRenderingFrame()->getDisplayFlag();
        auto sofa_flag = flags.get_or_create<SofaDisplayFlag>().get();
        ss_flags << *sofa_flag;

        sofa_menu->setAttribute("flags",ss_flags.str());
        sofa_menu->setAttribute("height",m_height);

        menu->insertEndChild(sofa_menu);
    }


private:
//    std::unordered_map<sofa::core::objectmodel::BaseObject *, bool > m_viewer;
//    std::weak_ptr<SofaObject> m_clicked;
//    bool m_open_popup,m_menu_displayed;
    float m_height,m_bottom_height;

};

}
