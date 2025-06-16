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

    Params<bool> d_expanded;

    SofaNodeRefGui(sofaplugin::AssistNode::SPtr node)
    : d_expanded(initParams(&d_expanded,false, "expand","Expand node gui"))
    , m_ID(this)
    , m_node(node)
    {}

    virtual ~SofaNodeRefGui() { }

    void drawHeader(NodeView * /*fw*/,double sz_x) {
        std::string taskType = m_node->getClassName();
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::PushID(&d_expanded.getValue());
        if (isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
        }
        ImGui::PopID();
        ImGui::SameLine();

        double name_size = ImGui::CalcTextSize(m_node->getName().c_str()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - name_size * 0.5,
                                   posc[1]));

        ImGui::TextUnformatted(m_node->getName().c_str());

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - class_template_size * 0.5,
                                   posc[1] + 15));

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();

        // ImGui::Spacing();
        // ImGui::GetWindowDrawList()->AddRectFilled(
        //     ImGui::GetCursorScreenPos(),
        //     ImGui::GetCursorScreenPos() + ImVec2(size_x, 0),
        //     ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    void drawPins(NodeView * fw, double sz_x) {
        std::vector<GuiPinData *> in;
        std::vector<GuiPinData *> out;
        getPins(fw,in,out);

        double sz_in=0;
        double sz_out=0;
        auto p = ImGui::GetCursorPos();
        for (unsigned i=0;i<in.size();i++) {
            double name_size = ImGui::CalcTextSize(in[i]->getOwner()->getName()).x;
            sz_in = std::max(sz_in,name_size);

            in[i]->draw(fw,0);
            ImGui::SameLine();
            ImGui::Text("%s",in[i]->getOwner()->getName());
        }

        ImGui::SetCursorPosY(p.y);
        for (unsigned i=0;i<out.size();i++) {
            double name_size = ImGui::CalcTextSize(out[i]->getOwner()->getName()).x;
            sz_out = std::max(sz_out,name_size);

            ImGui::SetCursorPosX(p.x+sz_x-name_size-40);
            ImGui::Text("%s",out[i]->getOwner()->getName());
            ImGui::SameLine();
            out[i]->draw(fw,0);
        }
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

    void getPins(NodeView * fw,std::vector<GuiPinData *> & in,std::vector<GuiPinData *> & out) {
        auto &obj = m_node->object;
        auto &child = m_node->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            object->getPins(fw,in,out);
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            node->getPins(fw,in,out);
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

    Vec2d getSize() {
        auto sz = ed::GetNodeSize(getId());

        auto name_size = ImGui::CalcTextSize(m_node->getName().c_str());
        double sz_x = name_size.x-20;
        double sz_y = sz[1];

        if (isExpanded()) {
            auto &obj = m_node->object;
            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;

                auto object = getGuiObject(obj[i].get());
                auto sz = object->getSize();
                sz_x = std::max(sz[0]+16,sz_x);
                sz_y += sz[1];
            }
            auto &child = m_node->child;
            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getGuiNode(child[i].get());
                auto sz = node->getSize();
                sz_x = std::max(sz[0]+16,sz_x);
                sz_y += sz[1];
            }
        }

        return Vec2d(sz_x,sz_y);
    }

    void draw(NodeView * fw, double x, double y,double sz_x) {
        // ContextParam & node_param = m_params[fw->getContextId()];

        // Vec2d size = getSize();

        Vec4f c(1.0,0.3,0.0,0.9);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);

        ed::SetNodePosition(getId(), ImVec2(x,y));
        // node_param.cursor_position = Vec2d(posc.x,posc.y);
        // ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));


        drawHeader(fw,sz_x);
        ImGui::Dummy(ImVec2(sz_x-10,0));

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x, 0),
            ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

        if (!isExpanded())
            drawPins(fw,sz_x);

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        ImVec2 posHeader = ImVec2(x,y+50);

        if (isExpanded()) {
            auto &obj = m_node->object;
            auto &child = m_node->child;

            double pos_y=0;
            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getGuiObject(obj[i].get());
                auto sz = object->getSize();
                object->draw(fw,x+15,posHeader[1]+pos_y,sz_x-15);
                ed::SetNodeZPosition(object->getId(),0);
                pos_y += sz[1];
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getGuiNode(child[i].get());
                auto sz = node->getSize();
                node->draw(fw,x+15,posHeader[1]+pos_y,sz_x-15);
                ed::SetNodeZPosition(node->getId(),0);
                pos_y += sz[1];
            }

            ImVec2 pos0(x+10,posHeader[1]);
            // // ImVec2 pos = ImGui::GetCursorPos();
            ImVec2 pos_end(pos0[0],pos0[1]+pos_y-5);

            auto drawList  = ImGui::GetWindowDrawList();
            // auto& editorStyle = ed::GetStyle();
            // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
            // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
            drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
        }
    }

    void dragAction(NodeView * /*fw*/) override {}

    void resizeAction(NodeView * /*fw*/) override {}

    void menuAction(NodeView * /*fw*/) override {}

    void doubleClickAction(NodeView * /*fw*/) override {}

    void drawTreeMenu(NodeView * fw) override {
        if (ImGui::TreeNodeEx(m_node->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::TreePop();
        }
    }

    std::string getInternalDataName() { return std::string("SofaNodeRef"); }

    ed::NodeId getId() const override { return m_ID; }

    bool isExpanded() const { return d_expanded.getValue(); }

    void group() { d_expanded.setValue(false); }

    void expand() { d_expanded.setValue(true); }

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

