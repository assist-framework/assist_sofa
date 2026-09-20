#if defined(__clang__)
#pragma clang diagnostic ignored "-Wkeyword-macro"
#endif
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofa/widget/SofaEventWidget.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/Utils.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

//////////////////////////////////////////////////////
/////Evil hack to access private members            //
/////Redefine all the private members as public !!! //
//////////////////////////////////////////////////////
#define private public
#define protected public

#include <sofa/component/statecontainer/MechanicalObject.h>

#undef protected
#undef private

namespace assist::sofaplugin {

static void draw_sofa_as_tree(AssistSofaObjectWrapper * obj) {
    if (ImGui::TreeNodeEx(obj->getSofa()->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
        if (!obj->getSofa()->getTemplateName().empty()) ImGui::Text("TemaplteName : %s",obj->getSofa()->getTemplateName().c_str());
        if (!obj->getSofa()->getNameSpaceName().empty()) ImGui::Text("NameSpaceName : %s",obj->getSofa()->getNameSpaceName().c_str());

        for (auto c : obj->getConnectable()) {
            if (auto d = dynamic_cast<core::BaseData*>(c))
                visual::draw_tree_param(d);
        }

        ImGui::Separator();
        ImGui::PushID(ImGuiID((long) obj));
        if (ImGui::TreeNodeEx("Sofa Links",ImGuiTreeNodeFlags_DefaultOpen)) {
            for (auto it=obj->getLinks().cbegin();it!=obj->getLinks().cend();it++) {
                ImGui::Text("%s: %s",(*it)->getName().c_str(),(*it)->getValueString().c_str());
            }
            ImGui::TreePop(); // for the hidden tree push above
        }
        ImGui::PopID();

        ImGui::TreePop();
    }
}

static void draw_sofa_as_tab(AssistSofaObjectWrapper * assist_obj) {

    if (ImGui::BeginTabBar(assist_obj->getSofa()->getPathName().c_str())) {
        if (ImGui::BeginTabItem("Data")) {
            for (auto c : assist_obj->getConnectable()) {
                if (auto d = dynamic_cast<core::BaseData*>(c))
                    visual::draw_tree_param(d);
            }

            if (auto lc = dynamic_cast<core::BaseLinkContainer*>(assist_obj)) {
                for (auto link : lc->getInOutputLinks()) {
                    visual::draw_tree_param(link);
                }

                for (auto it=lc->getDataIn().cbegin();it!=lc->getDataIn().cend();it++) {
                    visual::draw_tree_param(*it);
                }

                for (auto it=lc->getDataOut().cbegin();it!=lc->getDataOut().cend();it++) {
                    visual::draw_tree_param(*it);
                }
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



static void draw_sofaroot_as_tree(SofaRoot * obj) {
    if (ImGui::TreeNodeEx(obj->getSofaObject()->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
        if (!obj->assist::core::BaseNode::getTemplateName().empty()) ImGui::Text("TemaplteName : %s",obj->assist::core::BaseNode::getTemplateName().c_str());
        if (!obj->assist::core::BaseNode::getNamespaceName().empty()) ImGui::Text("NameSpaceName : %s",obj->assist::core::BaseNode::getNamespaceName().c_str());

        for (auto c : obj->getConnectable()) {
            if (auto d = dynamic_cast<core::BaseData*>(c))
                visual::draw_tree_param(d);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(obj)) {
            for (auto link : lc->getInOutputLinks()) {
                visual::draw_tree_param(link);
            }

            for (auto it=lc->getDataIn().cbegin();it!=lc->getDataIn().cend();it++) {
                visual::draw_tree_param(*it);
            }

            for (auto it=lc->getDataOut().cbegin();it!=lc->getDataOut().cend();it++) {
                visual::draw_tree_param(*it);
            }
        }

        ImGui::TreePop();
    }
}

static void draw_sofaroot_as_tab(SofaRoot * assist_obj) {

    if (ImGui::BeginTabBar(assist_obj->getPathName().c_str())) {
        if (ImGui::BeginTabItem("Data")) {
            for (auto it=assist_obj->getDataFields().cbegin();it!=assist_obj->getDataFields().cend();it++) {
                auto assist = sofaplugin::toAssistData(*it);
                if (assist) visual::draw_tree_param(assist);
            }

            if (auto lc = dynamic_cast<core::BaseLinkContainer*>(assist_obj)) {
                for (auto link : lc->getInOutputLinks()) {
                    visual::draw_tree_param(link);
                }

                for (auto it=lc->getDataIn().cbegin();it!=lc->getDataIn().cend();it++) {
                    visual::draw_tree_param(*it);
                }

                for (auto it=lc->getDataOut().cbegin();it!=lc->getDataOut().cend();it++) {
                    visual::draw_tree_param(*it);
                }
            }

            ImGui::EndTabItem();
        }

        // if (assist_obj->getSofa()->countLoggedMessages()) {
            if (ImGui::BeginTabItem("Messages")) {
                ImGui::Text("message : %s",assist_obj->getLoggedMessagesAsString().c_str());
                ImGui::EndTabItem();
            }
        // }

        if (ImGui::BeginTabItem("Info")) {
            ImGui::Text("class: %s",assist_obj->assist::core::BaseNode::getClassName().c_str());
            ImGui::Text("template: %s",assist_obj->assist::core::BaseNode::getTemplateName().c_str());
            ImGui::Text("namespace: %s",assist_obj->assist::core::BaseNode::getNamespaceName().c_str());

            ImGui::EndTabItem();
        }


        ImGui::EndTabBar();
    }
}



static void draw_sofanode_as_tree(sofaplugin::AssistSofaNodeWrapper* obj) {
    if (ImGui::TreeNodeEx(obj->getSofaObject()->getPathName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
        for (auto it=obj->getSofaObject()->getDataFields().cbegin();it!=obj->getSofaObject()->getDataFields().cend();it++) {
            auto assist = sofaplugin::toAssistData(*it);
            if (assist) visual::draw_tree_param(assist);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(obj)) {
            for (auto link : lc->getInOutputLinks()) {
                visual::draw_tree_param(link);
            }

            for (auto it=lc->getDataIn().cbegin();it!=lc->getDataIn().cend();it++) {
                visual::draw_tree_param(*it);
            }

            for (auto it=lc->getDataOut().cbegin();it!=lc->getDataOut().cend();it++) {
                visual::draw_tree_param(*it);
            }
        }

        ImGui::TreePop();
    }
}

static void draw_sofanode_as_tab(sofaplugin::AssistSofaNodeWrapper * assist_obj) {
    if (ImGui::BeginTabBar(assist_obj->getSofaObject()->getPathName().c_str())) {
        if (ImGui::BeginTabItem("Data")) {
            for (auto it=assist_obj->getSofaObject()->getDataFields().cbegin();it!=assist_obj->getSofaObject()->getDataFields().cend();it++) {
                auto assist = sofaplugin::toAssistData(*it);
                if (assist) visual::draw_tree_param(assist);
            }

            if (auto lc = dynamic_cast<core::BaseLinkContainer*>(assist_obj)) {
                for (auto link : lc->getInOutputLinks()) {
                    visual::draw_tree_param(link);
                }

                for (auto it=lc->getDataIn().cbegin();it!=lc->getDataIn().cend();it++) {
                    visual::draw_tree_param(*it);
                }

                for (auto it=lc->getDataOut().cbegin();it!=lc->getDataOut().cend();it++) {
                    visual::draw_tree_param(*it);
                }
            }

            ImGui::EndTabItem();
        }


        ImGui::EndTabBar();
    }
}

static void draw_assist_sofanode_as_tree(sofaplugin::AssistSofaNode * assist_obj) { draw_sofanode_as_tree(assist_obj); }

static void draw_assist_sofanode_as_tab(sofaplugin::AssistSofaNode * assist_obj) { draw_sofanode_as_tab(assist_obj); }

static void initialize_sofa_inspect(void) __attribute__((constructor));
static void initialize_sofa_inspect(void) {
    visual::TreeViewFactory::add<AssistSofaObjectWrapper>(&draw_sofa_as_tree);
    visual::TabViewFactory::add<AssistSofaObjectWrapper>(&draw_sofa_as_tab);

    visual::TreeViewFactory::add<SofaRoot>(&draw_sofaroot_as_tree);
    visual::TabViewFactory::add<SofaRoot>(&draw_sofaroot_as_tab);

    visual::TreeViewFactory::add<AssistSofaNodeWrapper>(&draw_sofanode_as_tree);
    visual::TabViewFactory::add<AssistSofaNodeWrapper>(&draw_sofanode_as_tab);


    visual::TreeViewFactory::add<AssistSofaNode>(&draw_assist_sofanode_as_tree);
    visual::TabViewFactory::add<AssistSofaNode>(&draw_assist_sofanode_as_tab);

}

}

