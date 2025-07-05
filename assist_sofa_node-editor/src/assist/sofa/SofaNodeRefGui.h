#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::visual {

class SofaNodeRefGui : public NodeActionGui, public core::InternalData {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaNodeRefGui> SPtr;
    typedef std::weak_ptr<SofaNodeRefGui> WPtr;

    Params<bool> p_expanded;
    Params<bool> p_detached;
    Params<Vec2d> p_pos_detached;
    Params<double> p_size_detached;

    SofaNodeRefGui(sofaplugin::AssistNode::SPtr node)
    : p_expanded(initParams(&p_expanded,false, "expand","Expand node gui"))
    , p_detached(initParams(&p_detached,false,"detached","attache or detach to sofa root"))
    , p_pos_detached(initParams(&p_pos_detached,Vec2d(0,0),"pos","Position in detached mode"))
    , p_size_detached(initParams(&p_size_detached,0.0,"size","Size in detached mode"))
    , m_ID(this)
    , m_node(node)
    {}

    virtual ~SofaNodeRefGui() { }

    float drawHeader(NodeView * /*fw*/,double sz_x) {
        std::string taskType = m_node->getClassName();

        std::string name = p_detached.getValue() ? m_node->getSofaObject()->getPathName() : m_node->getName();

        double name_size = ImGui::CalcTextSize(name.c_str()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        double posx = ImGui::GetCursorPosX();
        ImGui::PushID(&p_expanded.getValue());
        if (isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
        }
        ImGui::PopID();
        ImGui::SameLine();


        // double size_x = std::max(name_size,class_template_size);
        ImGui::SetCursorPosX(posx + (sz_x - name_size) * 0.5);
        ImGui::TextUnformatted(name.c_str());

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::SetCursorPosX(posx + (sz_x - class_template_size) * 0.5);
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();

        return std::max(name_size,class_template_size)+15;
    }

    float drawExternalPins(NodeView * fw, double sz_x) {
        float childs_width = 0.0;
        auto &obj = m_node->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            childs_width = std::max(childs_width,object->drawExternalPins(fw,sz_x));
        }

        auto &child = m_node->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (node->p_detached.getValue()) continue;
            childs_width = std::max(childs_width,node->drawExternalPins(fw,sz_x));
        }

        return childs_width;
    }

    void update_links() {
        auto &obj = m_node->object;
        auto &child = m_node->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            object->update_links();
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            node->update_links();
        }
    }

    void getLinks(std::vector<LinkGui*> & c) {
        auto &obj = m_node->object;
        auto &child = m_node->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            object->getLinks(c);
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            node->getLinks(c);
        }
    }

    void draw_detached(NodeView * fw) {
        if (p_detached.getValue()) {
            double x = p_pos_detached.getValue()[0];
            double y = p_pos_detached.getValue()[1];
            double sz_x = p_size_detached.getValue();

            Vec4f c(0.9,0.2,0.0,0.7);// = fw->getColor(getId());
            ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

            ed::BeginNode(m_ID);
            ed::SetNodePosition(getId(), ImVec2(x,y));
            ed::SetNodeZPosition(getId(),0);

            double h_sz = drawHeader(fw,sz_x);

            if (!isExpanded()) {
                double p_sz = drawExternalPins(fw,sz_x);
                h_sz = std::max(h_sz,p_sz);
            }

            ImGui::Dummy(ImVec2(sz_x-10,0));
            ed::EndNode();

            ImGui::PopStyleVar();
            ed::PopStyleColor();

            float node_sz_y = ed::GetNodeSize(getId()).y;
            float py = y + node_sz_y;

            if (isExpanded()) {
                auto &obj = m_node->object;
                auto &child = m_node->child;

                for (unsigned i=0;i<obj.size();i++) {
                    if (obj[i] == NULL) continue;
                    if (obj[i]->getClassName()=="RequiredPlugin") continue;
                    auto object = getGuiObject(obj[i].get());

                    auto child_sz = object->draw_in_sofa(fw,x,py,sz_x);

                    h_sz = std::max(h_sz,child_sz[0]+15);
                    py += child_sz[1] + 2;
                }

                for (unsigned i=0;i<child.size();i++) {
                    if (child[i] == NULL) continue;

                    auto node = getGuiNode(child[i].get());
                    if (node->p_detached.getValue()) continue;

                    auto child_sz = node->draw_in_sofa(fw,x,py,sz_x);

                    h_sz = std::max(h_sz,child_sz[0]+15);
                    py += child_sz[1] + 2;
                }

                ImVec2 pos0(x,y+node_sz_y);
                ImVec2 pos_end(x+sz_x+5,py+5);

                auto drawList  = ImGui::GetWindowDrawList();
                 auto& editorStyle = ed::GetStyle();
                // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
                // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
    //            drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
                drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
            }

            p_size_detached.setValue(h_sz);
        }

        auto &child = m_node->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());

            node->draw_detached(fw);
        }
    }

    Vec2d draw_in_sofa(NodeView * fw, double x,double y,double sz_x) {
        if (p_detached.getValue()) return Vec2d(0,0);
        p_pos_detached.setValue(Vec2d(x+sz_x,y));

        Vec4f c(1.0,0.3,0.0,0.9);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);
        ed::SetNodePosition(getId(), ImVec2(x,y));
        ed::SetNodeZPosition(getId(),0);

        double h_sz = drawHeader(fw,sz_x);

        if (!isExpanded()) {
            double p_sz = drawExternalPins(fw,sz_x);
            h_sz = std::max(h_sz,p_sz);
        }

        ImGui::Dummy(ImVec2(sz_x-10,0));
        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        float node_sz_y = ed::GetNodeSize(getId()).y;
        float py = y + node_sz_y;

        if (isExpanded()) {
            auto &obj = m_node->object;
            auto &child = m_node->child;

            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getGuiObject(obj[i].get());

                auto child_sz = object->draw_in_sofa(fw,x+15,py,sz_x-15);

                h_sz = std::max(h_sz,child_sz[0]+35);
                py += child_sz[1] + 2;
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getGuiNode(child[i].get());
                if (node->p_detached.getValue()) continue;

                auto child_sz = node->draw_in_sofa(fw,x+15,py,sz_x-15);

                h_sz = std::max(h_sz,child_sz[0]+15);
                py += child_sz[1] + 2;
            }

            ImVec2 pos0(x+10,y+node_sz_y);
            ImVec2 pos_end(x+10,py-5);

            auto drawList  = ImGui::GetWindowDrawList();
            // auto& editorStyle = ed::GetStyle();
            // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
            // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
            drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
        }

        return Vec2d(h_sz,py-y);
    }

    void dragAction(NodeView * /*fw*/) override {
        auto p = ed::GetNodePosition(getId());
        p_pos_detached.setValue(Vec2d(p.x,p.y));
    }

    void resizeAction(NodeView * /*fw*/) override {}

    void menuAction(NodeView * /*fw*/) override {
        if (ImGui::BeginPopup("Node Menu")) {
            if (p_detached.getValue()) {
                if (ImGui::Button("Attach")) {
                    p_detached.setValue(false);
                    ImGui::CloseCurrentPopup();
                }
            } else {
                if (ImGui::Button("Detach")) {
                    p_detached.setValue(true);
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::EndPopup();
        }
    }

    void doubleClickAction(NodeView * /*fw*/) override {}

    void drawTreeMenu(NodeView * fw) override {
        if (ImGui::TreeNodeEx(m_node->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::TreePop();
        }
    }

    std::string getInternalDataName() { return std::string("SofaNodeRef"); }

    ed::NodeId getId() const override { return m_ID; }

    bool isExpanded() const { return p_expanded.getValue(); }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    sofaplugin::AssistNode::SPtr getNode() { return m_node; }

    SofaObjectRefGui::SPtr getGuiObject(sofa::core::objectmodel::BaseObject::SPtr obj) {
        auto sofa_assist = sofaplugin::toAssist(obj);
        return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
    }

    SofaNodeRefGui::SPtr getGuiNode(sofa::simulation::Node::SPtr obj) {
        sofaplugin::AssistNode::SPtr sofa_assist = sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistNode>(obj);
        return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);

//        auto sofa_assist = sofaplugin::BaseAssistSofaObject::toAssist(obj);
//        return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist.get());
    }

private:
    ed::NodeId m_ID;
    sofaplugin::AssistNode::SPtr m_node;
};


}

