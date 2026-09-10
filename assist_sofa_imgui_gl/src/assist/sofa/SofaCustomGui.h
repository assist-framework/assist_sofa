// #pragma once

// #include <assist/core/type/Vec.h>
// #include <assist/visual/custom_gui/BaseCustomGUI.h>
// #include <assist/core/helper/Scheduler.h>
// #include <assist/core/model/Context.h>
// #include <assist/gl/GLContext.h>
// #include <assist/gl/GLMenu.h>
// #include <assist/sofaplugin/SofaRoot.h>
// #include <assist/gl/GLRenderingFrame.h>
// #include <assist/gl/interaction/InteractionFactory.h>
// #include <assist/sofa/gl/SofaObjectDrawer.h>
// #include <assist/sofaplugin/SofaAnimate.h>
// #include <assist/sofa/widget/SofaDataWidget.h>
// #include <assist/gl/GLRenderingFrame.h>
// #include <assist/sofa/gl/SofaSpringInteraction.h>
// #include <assist/visual/VisualFactory.h>

// namespace assist::sofaplugin {

// class SofaCustomGui : public visual::BaseCustomGUI {
// public:

//     SofaCustomGui()
//     : m_height(400)
//     , m_menuWidth(200)
//     {
// //        m_clicked = std::weak_ptr<SofaObject>();
// //        m_open_popup = false;
// //        m_menu_displayed = false;
//         m_local_camera = gl::CameraFactory::create("AbsoluteCamera");
//         m_local_camera->resetCamera();

//         m_local_interaction = SofaSpringInteraction::SPtr(new SofaSpringInteraction());

//         m_rendering.setCamera(m_local_camera.get());
//         // m_rendering.setInteraction(m_local_interaction.get());

//         init();
//     }

//     virtual ~SofaCustomGui() {
//         core::helper::Scheduler::removeScheduler(this);
//     }

//     void init() {
//         auto & sofa = m_rendering.d_display_flags.beginEdit();
//         sofa.setFlag("showAll",true);
//         sofa.setFlag("showVisual",true);
//         sofa.setFlag("showVisualModels",true);

// //        showAll = true;
// //        showVisual = true;
// //        showVisualModels = true;
// //        showBehavior = false;
// //        showBehaviorModels = false;
// //        showForceFields = false;
// //        showInteractionForceFields = false;

// //        showCollision = false;
// //        showCollisionModels = false;
// //        showBoundingCollisionModels = false;
// //        showDetectionOutputs = false;
// //        showMapping = false;
// //        showMappings = false;
// //        showMechanicalMappings = false;
// //        showOptions = false;
// //        showAdvancedRendering = false;
// //        showWireFrame = false;
// //        showNormals = false;

//         m_rendering.d_display_flags.endEdit();
//     }

//     void draw_menu() {
//         ImGui::BeginChild("Animation", ImVec2(0, 85),true);

//         for (auto it=core::RootContext::getRootContext()->getNodes().cbegin();it!=core::RootContext::getRootContext()->getNodes().cend();it++) {
//             if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
// //                sofa::simulation::Node * node = root->getSofaObject();
//                 if (root->d_accessor.getValue().isAnimated()) {
//                     if (ImGui::Button("Stop")) {
//                         root->d_accessor.getValue().stop();
//                     }
//                     ImGui::SameLine();
//                     ImGui::Text("Sofa FPS = %f",root->d_accessor.getValue().getFPS());
//                 } else {
//                     if (ImGui::Button("Animate")) {
//                         root->d_accessor.getValue().animate(0);
//                     }
//                     ImGui::SameLine();
//                     if (ImGui::Button("Step")) {
//                         root->d_accessor.getValue().step();
//                     }
//                 }
// //                ImGui::SameLine();
//             }
//         }



// //        ImGui::PushItemWidth(ImGui::CalcTextSize("Interaction").x * 1.5);
// //        unsigned item_current_idx_interaction = frame->d_interaction.getValue().getSelectedIndex();

// //        bool hasSelected_interaction = visual::comboSelection(gl::InteractionFactory::getRegisteredKeys(),item_current_idx_interaction,std::string("Interaction type"));
// //        if(hasSelected_interaction && (frame->d_interaction.getValue().getSelectedIndex() != item_current_idx_interaction))
// //        {
// //            frame->d_interaction.beginEdit().setSelectedIndex(item_current_idx_interaction);
// //            frame->d_interaction.endEdit();
// //            frame->getContext()->update();
// //        }

// //        ImGui::PopItemWidth();

//         ImGui::EndChild();

//         visual::Splitter("##Selection_Splitter", false, 4.0f, &m_height, &m_bottom_height, 200.0f, 100.0f);
//         m_bottom_height=ImGui::GetContentRegionAvail().y - m_height;
//         ImGui::BeginChild("Simulation", ImVec2(0, m_height),false);
//             drawSofaGUI();
//         ImGui::EndChild();

//         ImGui::BeginChild("Display Flags", ImVec2(0, m_bottom_height),false);
//             drawDisplayFlags();
//         ImGui::EndChild();
//     }

//     inline void updateFlags(gl::DisplayFlag & flag, const char * str) {
//         ImGui::PushID(&flag);

//         bool f = flag.getFlag(str);
//         if (ImGui::Checkbox(str,&f)) {
//             flag.setFlag(str,f);
//         }
//         ImGui::PopID();
//     }

//     void drawDisplayFlags() {
//         auto & flags = m_rendering.d_display_flags.beginEdit();

//         updateFlags(flags,"showAll");
//         updateFlags(flags,"showVisual");
//         updateFlags(flags,"showVisualModels");
//         updateFlags(flags,"showBehavior");
//         updateFlags(flags,"showBehaviorModels");
//         updateFlags(flags,"showForceFields");
//         updateFlags(flags,"showInteractionForceFields");
//         updateFlags(flags,"showCollision");
//         updateFlags(flags,"showCollisionModels");
//         updateFlags(flags,"showBoundingCollisionModels");
//         updateFlags(flags,"showDetectionOutputs");
//         updateFlags(flags,"showMapping");
//         updateFlags(flags,"showMappings");
//         updateFlags(flags,"showMechanicalMappings");
//         updateFlags(flags,"showOptions");
//         updateFlags(flags,"showAdvancedRendering");
//         updateFlags(flags,"showWireFrame");
//         updateFlags(flags,"showNormals");

//         m_rendering.d_display_flags.endEdit();
//     }

//     void drawSofaGUI() {
//         double width = ImGui::GetContentRegionAvail().x;
//         double height = ImGui::GetContentRegionAvail().y;

//         ImGui::BeginChildFrame(reinterpret_cast<unsigned long>(this),ImVec2(width,height - 10),false);
//         for (auto it=core::RootContext::getRootContext()->getNodes().cbegin();it!=core::RootContext::getRootContext()->getNodes().cend();it++) {
//             if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
//                 addTreeObjects(root->getSofaObject(),width,false);
//             }
//         }
//         ImGui::EndChildFrame();

// //        if (m_open_popup) {
// //            ImGui::OpenPopup("AddWidgetSofa");
// //        }

// //        m_open_popup = false;

// //        SofaObject::SPtr sofa = m_clicked.lock();
// //        if (sofa!=NULL && m_menu_displayed && ImGui::BeginPopup("AddWidgetSofa")) {
// //            // visual::ActionMenuFactory::draw_as_tree(sofa);
// //            ImGui::EndPopup();
// //        } else m_menu_displayed = false;
//     }

// //    void animate() {
// ////        for (auto it=core::RootContext::getRootContext()->getGroups().cbegin();it!=core::RootContext::getRootContext()->getGroups().cend();it++) {
// ////            if (std::shared_ptr<SofaRoot> root = std::dynamic_pointer_cast<SofaRoot>(*it)) {
// ////                a->animate();
// ////            }
// ////        }
// //    }

// //    void stop() {
// //        for (auto it=core::RootContext::getRootContext()->getTasks().cbegin();it!=core::RootContext::getRootContext()->getTasks().cend();it++) {
// //            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
// //                a->stop();
// //            }
// //        }
// //    }

// //    void step() {
// //        for (auto it=core::RootContext::getRootContext()->getTasks().cbegin();it!=core::RootContext::getRootContext()->getTasks().cend();it++) {
// //            if (std::shared_ptr<SofaAnimate> a = std::dynamic_pointer_cast<SofaAnimate>(*it)) {
// //                a->step();
// //            }
// //        }
// //    }

//     void addTreeObjects(sofa::core::objectmodel::BaseNode * node, float width, bool addTreeNode = true)
//     {
//         bool draw = true;
//         if(addTreeNode)
//             draw = ImGui::TreeNodeEx(node->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth);

//         if (draw) {
//             for (unsigned i = 0; i < node->getContext()->getObjects(sofa::core::objectmodel::Context::Local).size(); i++)
//             {
//                 if (ImGui::Selectable(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]->getName().c_str(),false,ImGuiSelectableFlags_None|ImGuiSelectableFlags_AllowDoubleClick,ImVec2(width-5,ImGui::GetFontSize())))
//                 {
//                     visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
//                     if (mw) {
//                         sofa::core::objectmodel::BaseObject * sofa_obj = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
//                         mw->addPopupWidget([sofa_obj]() {
//                             visual::TabViewFactory::invoke(sofa_obj);
//                             return true;
//                         },sofa_obj->getPathName());
//                     }

// //                    if (ImGui::GetIO().MouseClicked[1]) {
// //                        m_clicked = findSofaObject(node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i]);
// //                        m_open_popup=true;
// //                        m_menu_displayed=true;
// //                    }
// //                    sofa::core::objectmodel::BaseObject * sofaObject = node->getContext()->getObjects(sofa::core::objectmodel::Context::Local)[i];
// //                    if(m_viewer.find(sofaObject) == m_viewer.end())
// //                        m_viewer.insert(std::make_pair(sofaObject, true));

//                 }
//             }

//             for (unsigned i = 0; i < node->getChildren().size(); i++)
//             {
//                 addTreeObjects(node->getChildren()[i],width);
//             }

//         }
//         if(addTreeNode && draw)
//             ImGui::TreePop();



//     }

// //    SofaObject::SPtr findSofaObject(sofa::core::objectmodel::BaseObject * sofa) {
// //        assist::core::RootContext::getRootContext()->allocate_fast_access<SofaObject>();

// //        auto sofa_objects = assist::core::RootContext::getRootContext()->getFastAccess<SofaObject>()->get();
// //        for (auto it=sofa_objects.cbegin();it!=sofa_objects.cend();it++) {
// //            if ((*it)->getSofaObject() == sofa) {
// //                return *it;
// //            }
// //        }

// //        return NULL;
// //    }

//     bool drawSofaObject(std::pair<sofa::core::objectmodel::BaseObject * const, bool> & _pair)
//     {
//         if(!_pair.second) return false;

//         ImGui::Begin(_pair.first->getName().c_str(), &(_pair.second));

//         for(auto it = _pair.first->getDataFields().begin(); it!=_pair.first->getDataFields().end(); ++it)
//         {
//             if(ImGui::TreeNodeEx((*it)->getName().c_str(),ImGuiTreeNodeFlags_SpanAvailWidth))
//             {
//                 char * inputChar;
//                 int inputSize = std::max(500,(int) ((*it)->getValueString().size())*2);
//                 inputChar = new char[inputSize];
//                 strcpy(inputChar,(*it)->getValueString().c_str());
//                 if(ImGui::InputText(" ",inputChar,inputSize))
//                 {
//                     (*it)->read(std::string(inputChar));
//                 }
//                 ImGui::TreePop();
//             }
//         }
//         ImGui::SetCursorPosX(fmax(ImGui::GetCursorPosX(),ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x*0.5 - ImGui::CalcTextSize("Copy path").x*0.5));
//         if(ImGui::Button("Copy path"))
//             ImGui::SetClipboardText(_pair.first->getPathName().c_str());

//         ImGui::End();

//         return true;
//     }

//     void draw(visual::MainWindow *) {
//         // float rightPaneWidth = ImGui::GetWindowWidth()-100-m_menuWidth;
//         // visual::Splitter("##Splitter", true, 4.0f, &m_menuWidth, &rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);


//         // ImGui::SameLine();

//         float rightPaneWidth = ImGui::GetContentRegionAvail().x-m_menuWidth;
//         visual::Splitter("##Splitter", true, 4.0f, &m_menuWidth, &rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);

//         ImGui::BeginChild("Selection", ImVec2(m_menuWidth, 0), false);
//         if (m_menuWidth>MINIMUM_SPLITTER_WIDTH) {
//             draw_menu();
//         }
//         ImGui::EndChild();
//         ImGui::SameLine();

//         auto topLeft = ImGui::GetCursorScreenPos();
//         auto sz = ImGui::GetContentRegionAvail();
//         ImGui::BeginChild("OpenGL", ImVec2(rightPaneWidth, 0), false);
//         m_rendering.draw(sz.x,sz.y);
//         ImGui::EndChild();

//         handleMouseEvents(topLeft,ImGui::GetMousePos());
//     }

//     void handleMouseEvents(const ImVec2 & topLeft,const ImVec2 & mouse_pos) {
//         //        auto mouse_pos = ImGui::GetMousePos();

//         if (mouse_pos.x<topLeft.x) return;
//         if (mouse_pos.y<topLeft.y) return;

//         //Capture mouse event for GL camera settings
//         // ImGui::SetItemUsingMouseWheel();
//         ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);

//         if(ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
//             m_rendering.mouseLeftPressed(mouse_pos.x,mouse_pos.y);
//         } else if(ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
//             m_rendering.mouseRightPressed(mouse_pos.x,mouse_pos.y);
//         } else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
//             m_rendering.mouseMoveEvent(mouse_pos.x,mouse_pos.y);
//         } else if (ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
//             m_rendering.mouseMoveEvent(mouse_pos.x,mouse_pos.y);
//         } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
//             m_rendering.mouseLeftReleased();
//         } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
//             m_rendering.mouseRightReleased();
//         }

//         float MW = ImGui::GetIO().MouseWheel;
//         if(MW != 0.0) m_rendering.wheelEvent(ImGui::GetIO().MouseWheel);
//     }


// private:
// //    std::unordered_map<sofa::core::objectmodel::BaseObject *, bool > m_viewer;
// //    std::weak_ptr<SofaObject> m_clicked;
// //    bool m_open_popup,m_menu_displayed;
//     float m_height,m_bottom_height;
//     float m_menuWidth;
//     gl::GLRenderingFrame m_rendering;

//     std::shared_ptr<gl::BaseCamera> m_local_camera; //in cast the camera was created by the factory --> keep the pointer
//     std::shared_ptr<gl::BaseInteraction> m_local_interaction; //in cast the camera was created by the factory

// };

// }
