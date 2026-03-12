#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofa/widget/SofaEventWidget.h>
#include <assist/visual/VisualFactory.h>

namespace assist::sofaplugin {

static void draw_sofa_as_tree(AssistSofaObjectWrapper * obj) {
    if (ImGui::TreeNodeEx(obj->getName(),ImGuiTreeNodeFlags_DefaultOpen)) {

        auto data_widget = obj->internalData().get_or_create<sofaplugin::SofaDataWidget>();
        for (auto it=obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
            data_widget->draw_sofa(*it);
        }

        ImGui::Separator();
        ImGui::PushID(ImGuiID((long) obj));
        //            if (ImGui::TreeNode("Sofa Links")) {
        if (ImGui::TreeNodeEx("Sofa Links",ImGuiTreeNodeFlags_DefaultOpen)) {
            for (auto it=obj->getLinks().cbegin();it!=obj->getLinks().cend();it++) {
                ImGui::Text("%s: %s",(*it)->getName().c_str(),(*it)->getValueString().c_str());
            }
            ImGui::TreePop(); // for the hidden tree push above
        }
        ImGui::PopID();

        // if (obj->getParams().size()) {
        //     ImGui::Separator();
        // }

        ImGui::TreePop();
    }
}

// static void draw_sofa_as_menu(BaseAssistSofaWrapper * obj) {
//     static char s_filter[256];
//     if (ImGui::BeginPopup("Node Menu")) {
//         ImGui::Text("%s",obj->getName());

//         ImGui::InputText("Filter", s_filter, 256);
//         auto filter = visual::to_lower(s_filter);

//         ImGui::Separator();

//         for (auto it=obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
//             if (!filter.empty()) {
//                 auto match = visual::to_lower((*it)->getName()).find(filter) != std::string::npos;
//                 if (!match) continue;
//             }
//             auto c = sofaplugin::toAssist(*it).get();
//             bool exported = m_show_sofa.contains(c);
//             if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
//                 if (exported) m_show_sofa.insert(c);
//                 else m_show_sofa.erase(c);
//             }
//         }

//         ImGui::EndPopup();
//     } else {
//         memset(s_filter,0,256);
//     }
// }

static void draw_sofa_as_tab(AssistSofaObjectWrapper * assist_obj) {
    auto data_widget = assist_obj->internalData().get_or_create<SofaDataWidget>();

    if (ImGui::BeginTabBar(assist_obj->getSofa()->getPathName().c_str())) {
        if (ImGui::BeginTabItem("Data")) {
            for (auto it=assist_obj->getDataFields().cbegin();it!=assist_obj->getDataFields().cend();it++) {
                data_widget->draw_sofa(*it);
            }

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Links")) {
            for (auto it=assist_obj->getSofa()->getLinks().cbegin();it!=assist_obj->getSofa()->getLinks().cend();it++) {
                ImGui::Text("%s: %s",(*it)->getName().c_str(),(*it)->getValueString().c_str());
            }

            // for (auto it=assist_obj->getSofa()->getLinkAliases().cbegin();it!=assist_obj->getSofa()->getLinkAliases().cend();it++) {
            //     ImGui::Text("%s: %s",it->first.c_str(),it->second->getValueString().c_str());
            // }

            ImGui::EndTabItem();
        }

        // if (assist_obj->getSofa()->countLoggedMessages()) {
            if (ImGui::BeginTabItem("Messages")) {
                ImGui::Text("message : %s",assist_obj->getSofa()->getLoggedMessagesAsString().c_str());
                ImGui::EndTabItem();
            }
        // }

        if (ImGui::BeginTabItem("Info")) {
            ImGui::Text("class: %s",assist_obj->getSofa()->getClassName().c_str());
            ImGui::Text("template: %s",assist_obj->getSofa()->getTemplateName().c_str());
            ImGui::Text("namespace: %s",assist_obj->getSofa()->getNameSpaceName().c_str());

            ImGui::EndTabItem();
        }


        ImGui::EndTabBar();
    }
}


static int initialize_widget() {

    visual::TreeViewFactory::add<AssistSofaObjectWrapper>(&draw_sofa_as_tree);
    // visual::ActionMenuFactory::add<BaseAssistSofaWrapper>(&draw_sofa_as_menu);
    visual::TabViewFactory::add<AssistSofaObjectWrapper>(&draw_sofa_as_tab);


    visual::WidgetFactory::RegisterClass()
    .add_widget<SofaVisualParamsWidget >()
    //.add_widget<SofaSimulationWidget >()
    .add_widget<SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord>, sofa::defaulttype::Vec3dTypes::Coord, double >  >()
    .add_widget<SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord>, sofa::defaulttype::Rigid3dTypes::Coord, double >  >()
    //.add_widget<SofaEventWidget>()
    ;

    return 0;
}

int initWidget = initialize_widget();

}
