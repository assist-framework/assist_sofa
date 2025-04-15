#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofaplugin/AssistSofaContext.h>

namespace assist::visual {

class SofaNodeRefGui : public NodeActionGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaNodeRefGui> SPtr;
    typedef std::weak_ptr<SofaNodeRefGui> WPtr;

    SofaNodeRefGui(sofa::simulation::Node * node)
    : m_ID(this)
    , m_node(node)
    , m_expanded(false)
    {}

    virtual ~SofaNodeRefGui() { }

    void drawHeader(NodeView * /*fw*/,double sz_x) {
        std::string taskType = m_node->getClassName();
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::PushID(&m_expanded);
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
        std::vector<NodePinGui*> c;
        getPins(fw,c);

        for (unsigned i=0;i<c.size();i++) {
            c[i]->draw(fw,sz_x-10);
        }
    }

    void update_links() {
        sofa::simulation::Node * sofa_root = m_node;

        auto &obj = sofa_root->object;
        auto &child = sofa_root->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getObject(obj[i].get());
            object->update_links();
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getNode(child[i].get());
            node->update_links();
        }
    }

    void getPins(NodeView * fw,std::vector<NodePinGui*> & c) {
        sofa::simulation::Node * sofa_root = m_node;

        auto &obj = sofa_root->object;
        auto &child = sofa_root->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getObject(obj[i].get());
            object->getPins(fw,c);
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getNode(child[i].get());
            node->getPins(fw,c);
        }
    }

    void getLinks(std::vector<LinkGui*> & c) {
        sofa::simulation::Node * sofa_root = m_node;

        auto &obj = sofa_root->object;
        auto &child = sofa_root->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getObject(obj[i].get());
            object->getLinks(c);
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getNode(child[i].get());
            node->getLinks(c);
        }
    }

    Vec2d getSize() {
        auto sz = ed::GetNodeSize(getId());

        auto name_size = ImGui::CalcTextSize(m_node->getName().c_str());
        double sz_x = name_size.x-20;
        double sz_y = sz[1];

        if (isExpanded()) {
            sofa::simulation::Node * sofa_root = m_node;
            auto &obj = sofa_root->object;
            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;

                auto object = getObject(obj[i].get());
                auto sz = object->getSize();
                sz_x = std::max(sz[0]+16,sz_x);
                sz_y += sz[1];
            }
            auto &child = sofa_root->child;
            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getNode(child[i].get());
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

        Vec4f c(1.0,0.3,0.0,1.0);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);

        ed::SetNodePosition(getId(), ImVec2(x,y));
        // node_param.cursor_position = Vec2d(posc.x,posc.y);
        // ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));


        drawHeader(fw,sz_x);
        ImGui::Dummy(ImVec2(sz_x-10,0));

        if (!isExpanded())
            drawPins(fw,sz_x);

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        ImVec2 posHeader = ImVec2(x,y+50);

        if (isExpanded()) {
            sofa::simulation::Node * sofa_root = m_node;

            auto &obj = sofa_root->object;
            auto &child = sofa_root->child;

            double pos_y=0;
            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getObject(obj[i].get());
                auto sz = object->getSize();
                object->draw(fw,x+15,posHeader[1]+pos_y,sz_x-15);
                ed::SetNodeZPosition(object->getId(),0);
                pos_y += sz[1];
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getNode(child[i].get());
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

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {}

    void menuAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    void drawTreeMenu(NodeView * fw) {}

    std::string getInternalDataName() { return std::string("SofaNodeRef"); }

    ed::NodeId getId() const override { return m_ID; }

    bool isExpanded() const { return m_expanded; }

    void group() { m_expanded = false; }

    void expand() { m_expanded = true; }

private:
    ed::NodeId m_ID;
    sofa::simulation::Node * m_node;
    bool m_expanded;
    std::map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<SofaObjectRefGui> > m_sofa_object;
    std::map<sofa::simulation::Node *,std::shared_ptr<SofaNodeRefGui> > m_sofa_nodes;

    BaseSofaObjectRefGui::SPtr getObject(sofa::core::objectmodel::BaseObject::SPtr obj) {
        auto warp = sofaplugin::AssistSofaContext::get_wrapped(obj.get());
        if (warp) return warp->internalData().get_or_create<BaseSofaObjectRefGui,SofaWarpObjectGui>(warp);

        auto it = m_sofa_object.find(obj.get());
        if (it == m_sofa_object.cend()) {
            std::shared_ptr<SofaObjectRefGui> gui(new SofaObjectRefGui(obj.get()));
            m_sofa_object[obj.get()] = gui;
            return gui;
        }
        return it->second;
    }

    SofaNodeRefGui::SPtr getNode(sofa::simulation::Node::SPtr obj) {
        auto it = m_sofa_nodes.find(obj.get());
        if (it == m_sofa_nodes.cend()) {
            std::shared_ptr<SofaNodeRefGui> gui(new SofaNodeRefGui(obj.get()));
            m_sofa_nodes[obj.get()] = gui;
            return gui;
        }
        return it->second;
    }

};


}

