#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/visual/Utils.h>

namespace assist::visual {

class SofaNodeRefGui : public virtual BaseNodeGui, public virtual ExpandableNodeGui {
public:

    // Params<bool> p_expanded;
    Params<bool> p_detached;

    class SofaNodeRefGuiInTree : public NodeActionGui, public core::InternalData {
    public:

        typedef std::shared_ptr<SofaNodeRefGuiInTree> SPtr;
        typedef std::weak_ptr<SofaNodeRefGuiInTree> WPtr;

        SofaNodeRefGuiInTree(SofaNodeRefGui * parent)
        : m_parent(parent)
        , m_ID(this)
        {}

        void dragAction(NodeView * /*fw*/, Vec2d ) override {}

        void resizeAction(NodeView * /*fw*/) override {}

        void menuAction(NodeView * /*fw*/) override {
            if (m_parent->m_node->isDetached()) {
                if (ImGui::Button("Attach")) {
                    m_parent->p_detached.setValue(false);
                    ImGui::CloseCurrentPopup();
                }
            } else {
                if (ImGui::Button("Detach")) {
                    m_parent->p_detached.setValue(true);
                    ImGui::CloseCurrentPopup();
                }
            }
        }

        void doubleClickAction(NodeView * /*fw*/) override {
            ed::ClearSelection();
            ed::SelectNode(m_parent->getId());
            ed::NavigateToSelection(false);
        }

        // void showInsight(std::chrono::system_clock::time_point &, void *&) override {

        // }

        void drawTreeMenu(NodeView * ) override {
            visual::TreeViewFactory::invoke(m_parent->m_node);
        }

        Vec2d draw_in_tree(NodeView * /*fw*/, double x,double y,double sz_x) {
            ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(0.6,0.1,0.0,0.9));
            // ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

            float h_y_sz = ImGui::GetCursorPosY();

            ed::BeginNode(m_ID);
            ed::SetNodePosition(getId(), ImVec2(x,y));
            ImGui::Dummy(ImVec2(sz_x-10,0));

            std::string name = m_parent->getName();

            double name_size = ImGui::CalcTextSize(name.c_str()).x;

            double posx = ImGui::GetCursorPosX();

            // double size_x = std::max(name_size,class_template_size);
            ImGui::SetCursorPosX(posx + (sz_x - name_size) * 0.5);
            ImGui::TextUnformatted(name.c_str());
            ImGui::SetCursorPosX(posx + (sz_x - 70) * 0.5);
            ImGui::TextUnformatted("[DETACHED]");

            ed::EndNode();

            // ImGui::PopStyleVar();
            ed::PopStyleColor();

            h_y_sz = ImGui::GetCursorPosY() - h_y_sz;

            auto p = ed::GetNodePosition(getId());
            m_parent->m_absolute_position = Vec2d(p.x,p.y);

            return Vec2d(sz_x,h_y_sz);
        }

        ed::NodeId getId() const override { return m_ID; }

    private:
        SofaNodeRefGui * m_parent;
        ed::NodeId m_ID;
    };

    SofaNodeRefGui(sofaplugin::AssistSofaNodeWrapper * node)
    : BaseNodeGui()
    , ExpandableNodeGui()
    , p_detached(_init("detached","Draw node detached"))
    , m_node(node)
    , m_in_tree(this) {
        p_detached.add_callback([this](){
            m_node->setDetached(p_detached.getValue());
        });
    }

    virtual ~SofaNodeRefGui() { }

    float drawHeader(float size) override {
        return doDrawHeader(size, getName());
    }

    const char * getName() const override { return m_node->getName(); }

    void deleteNode() override {}

    void get_links(std::unordered_set<LinkGui*> & links) override {
        auto &obj = m_node->getSofaObject()->object;
        auto &child = m_node->getSofaObject()->child;

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            object->get_links(links);
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->get_links(links);
        }

        auto * params_container = dynamic_cast<core::ParamsContainer*>(m_node);
        auto * link_container = dynamic_cast<core::BaseLinkContainer*>(m_node);
        auto * task_container = dynamic_cast<core::TaskContainer*>(m_node);
        auto * data_node = dynamic_cast<core::BaseDataNode*>(m_node);

        if(link_container) {
            for (auto param : params_container->getParams()){
                auto data_link = NodeEditor::toPinGui(param->toConnectable());
                if(!data_link) continue;

                data_link->get_links(links);
            }
        }

        ///INOUT
        if(link_container) {
            for (auto link : link_container->getLinks()) {
                if(!dynamic_cast<core::BaseDataLinkInOut*>(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                data_link->get_links(links);
            }
        }
        if(data_node) {
            auto pin_data_connection = NodeEditor::toPinGui(data_node);
            if (! pin_data_connection) return;
            pin_data_connection->get_links(links);
        }

        ///INPUT
        if (link_container) {
            for (auto link : link_container->getLinks()) {
                if(!dynamic_cast<core::BaseDataListInput*>(link)
                && !dynamic_cast<core::BaseDataLinkIn*>(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                data_link->get_links(links);
            }
        }

        ///OUTPUT
        if (link_container) {
            for (auto it=link_container->getDataOuts().cbegin();it!=link_container->getDataOuts().cend();it++) {
                core::BaseDataOut * link = *it;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                data_link->get_links(links);
            }

            for (auto it=link_container->getLinks().cbegin();it!=link_container->getLinks().cend();it++) {
                core::BaseLink * link = *it;
                if(!dynamic_cast<core::BaseDataLinkOut*>(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                data_link->get_links(links);
            }
        }

        ///TASKS
        if(task_container && task_container->getTasks().size()) {
            for(core::BaseLocalTask* task : task_container->getTasks()) {
                auto task_link = NodeEditor::toPinGui(task);
                if(!task_link) continue;

                task_link->get_links(links);
            }
        }
    }

    void drawPins(NodeView * fw) {
    //    ImGui::Spacing();
        ImVec2 size(p_size.getValue()[0] - size_padding_x(), p_size.getValue()[1]);

        ImVec2 posc = ImGui::GetCursorPos();

        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;
        float sz_task = 0;

        double py = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0,0));

        auto * params_container = dynamic_cast<core::ParamsContainer*>(m_node);
        auto * link_container = dynamic_cast<core::BaseLinkContainer*>(m_node);
        auto * task_container = dynamic_cast<core::TaskContainer*>(m_node);
        auto * data_node = dynamic_cast<core::BaseDataNode*>(m_node);

        ///PARAMS
        if(link_container && fw->show_data_links()) {
            for (auto param : params_container->getParams()){
                auto data_link = NodeEditor::toPinGui(param->toConnectable());
                if(!data_link) continue;
                sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
            }
        }

        ///INOUT
        if(link_container && fw->show_data_links()) {
            for (auto link : link_container->getLinks()) {
                if(!dynamic_cast<core::BaseDataLinkInOut*>(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
            }
        }
        if(data_node) {
            auto pin_data_connection = NodeEditor::toPinGui(data_node);
            if (! pin_data_connection) return;
            sz_inout = std::max(sz_inout, pin_data_connection->draw(fw,size.x));
        }

        ///INPUT
        double pos_y = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0,0));

        if (link_container && fw->show_data_links()) {
            for (auto link : link_container->getLinks()) {
                if(!dynamic_cast<core::BaseDataListInput*>(link)
                && !dynamic_cast<core::BaseDataLinkIn*>(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                sz_in = std::max(sz_in, data_link->draw(fw, size.x));
            }
        }

        double pos_y_in = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(pos_y);
        ImGui::Dummy(ImVec2(0,0));

        ///OUTPUT
        if (link_container && fw->show_data_links()) {
            for (auto it=link_container->getDataOuts().cbegin();it!=link_container->getDataOuts().cend();it++) {
                core::BaseDataOut * link = *it;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                sz_out = std::max(sz_out, data_link->draw(fw,size.x));
            }

            for (auto it=link_container->getLinks().cbegin();it!=link_container->getLinks().cend();it++) {
                core::BaseLink * link = *it;
                if(!dynamic_cast<core::BaseDataLinkOut*>(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                if(!data_link) continue;

                sz_out = std::max(sz_out, data_link->draw(fw,size.x));
            }
        }

        double pos_y_out = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(std::max(pos_y_in,pos_y_out));
        ImGui::Dummy(ImVec2(0,0));

        ///TASKS
        if(task_container && fw->show_tasks() && task_container->getTasks().size()) {
            ImGui::SetCursorPosX(posc.x);
            ImGui::Dummy(ImVec2(0,0));

            for(core::BaseLocalTask* task : task_container->getTasks()) {
                auto task_link = NodeEditor::toPinGui(task);
                if(!task_link) continue;

                sz_task = std::max(sz_task, task_link->draw(fw,size.x));
            }
        }

        double sizeX = std::max(std::max(sz_in + sz_out + 100, sz_inout), sz_task);
        double sizeY = ImGui::GetCursorPosY() - py;

        m_header_size[0] = std::max(m_header_size[0],sizeX);
        m_header_size[1] += sizeY + size_padding_y();
    }

    void draw(NodeView * fw) override {
        Vec2d pos = p_position.getValue();
        double sz_x = p_size.getValue()[0];

        Vec4f c(0.9,0.2,0.0,0.7);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);
        ed::SetNodePosition(getId(), ImVec2(pos[0], pos[1]));
        float h_y_sz = ImGui::GetCursorPosY();
        double h_sz = drawHeader(sz_x);

        drawPins(fw);
        if (!isExpanded()) {
            double p_sz = draw_connected_external_pins(fw,sz_x);
            h_sz = std::max(h_sz,p_sz);
        }

        ImGui::Dummy(ImVec2(sz_x-10,0));
        m_header_size[0] = std::max(m_header_size[0],h_sz);
        m_header_size[1] = ImGui::GetCursorPosY() - h_y_sz;
        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        float node_sz_y = ed::GetNodeSize(getId()).y;
        float py = pos[1];

        if (isExpanded()) {
            auto &obj = m_node->getSofaObject()->object;
            auto &child = m_node->getSofaObject()->child;

            auto z_group = ed::GetNodeZPosition(getId());

            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getGuiObject(obj[i].get());
                if (!object) continue;

                auto child_sz = object->draw_in_sofa(fw,pos[0],node_sz_y+py,sz_x);
                ed::SetNodeZPosition(object->getId(),z_group+1);

                h_sz = std::max(h_sz,child_sz[0]+15);
                py += child_sz[1] + 2;
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getGuiNode(child[i].get());
                if (!node) continue;
                // if (node->p_detached.getValue()) continue;

                ed::SetNodeZPosition(node->getId(),z_group+1);
                auto child_sz = node->draw_in_sofa(fw,pos[0],node_sz_y+py,sz_x);

                h_sz = std::max(h_sz,child_sz[0]+15);
                py += child_sz[1] + 2;
            }

            ImVec2 pos0(pos[0],pos[1]+node_sz_y);
            ImVec2 pos_end(pos[0]+sz_x+7,node_sz_y+py+3);

            auto drawList  = ImGui::GetWindowDrawList();
             auto& editorStyle = ed::GetStyle();
            // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
            // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
//            drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
            drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,3);
        }

        m_header_size[0] = std::max(m_header_size[0],h_sz);

        // m_header_size[0] = h_sz;
        p_size.setValue({
            m_header_size[0],
            ImGui::GetCursorPosY() - h_y_sz
        });

        auto &child = m_node->getSofaObject()->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->draw_detached(fw);
        }

        auto p = ed::GetNodePosition(getId());
        m_absolute_position = Vec2d(p.x,p.y);
    }

    void draw_detached(NodeView * fw) {
        if (! m_node->isDetached()) return;

        Vec2d pos = p_position.getValue();
        double sz_x = p_size.getValue()[0];

        Vec4f c(0.9,0.2,0.0,0.7);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);
        ed::SetNodePosition(getId(), ImVec2(pos[0], pos[1]));
        float h_y_sz = ImGui::GetCursorPosY();
        double h_sz = doDrawHeader(sz_x,m_node->getSofaObject()->getPathName().c_str());

        drawPins(fw);
        if (!isExpanded()) {
            double p_sz = draw_connected_external_pins(fw,sz_x);
            h_sz = std::max(h_sz,p_sz);
        }

        ImGui::Dummy(ImVec2(sz_x-10,0));
        m_header_size[0] = h_sz;
        m_header_size[1] = ImGui::GetCursorPosY() - h_y_sz;
        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        float node_sz_y = ed::GetNodeSize(getId()).y;
        float py = pos[1];

        if (isExpanded()) {
            auto &obj = m_node->getSofaObject()->object;
            auto &child = m_node->getSofaObject()->child;

            auto z_group = ed::GetNodeZPosition(getId());

            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getGuiObject(obj[i].get());
                if (!object) continue;

                auto child_sz = object->draw_in_sofa(fw,pos[0],node_sz_y+py,sz_x);
                ed::SetNodeZPosition(object->getId(),z_group+1);

                h_sz = std::max(h_sz,child_sz[0]+15);
                py += child_sz[1] + 2;
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getGuiNode(child[i].get());
                if (!node) continue;
                // if (node->p_detached.getValue()) continue;

                ed::SetNodeZPosition(node->getId(),z_group+1);
                auto child_sz = node->draw_in_sofa(fw,pos[0],node_sz_y+py,sz_x);

                h_sz = std::max(h_sz,child_sz[0]+15);
                py += child_sz[1] + 2;
            }

            ImVec2 pos0(pos[0],pos[1]+node_sz_y);
            ImVec2 pos_end(pos[0]+sz_x+7,node_sz_y+py+3);

            auto drawList  = ImGui::GetWindowDrawList();
             auto& editorStyle = ed::GetStyle();
            // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
            // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
//            drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
            drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,3);
        }

        m_header_size[0] = std::max(m_header_size[0],h_sz);

        // m_header_size[0] = h_sz;
        p_size.beginEdit() = {
            m_header_size[0],
            ImGui::GetCursorPosY() - h_y_sz
        };
        p_size.endEdit();

        auto &child = m_node->getSofaObject()->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->draw_detached(fw);
        }

        auto p = ed::GetNodePosition(getId());
        m_absolute_position = Vec2d(p.x,p.y);
    }

    void add_external(std::unordered_set<core::BaseConnectable*> & external,core::BaseConnectable* c) {
        if (c->getConnectableOwner() == m_node) return;
        external.insert(c);
    }

    float draw_connected_external_pins(NodeView * fw, double sz) {
        std::unordered_set<core::BaseConnectable*> external;
        for (auto n : core::Context::getRootContext()->getNodes()) {
            for (auto conn : n->getConnections()) {
                if (m_node->isChild(conn->first->getConnectableOwner()) && ! m_node->isChild(conn->second->getConnectableOwner())) {
                    add_external(external,conn->first);
                } else if (! m_node->isChild(conn->first->getConnectableOwner()) && m_node->isChild(conn->second->getConnectableOwner())) {
                    add_external(external,conn->second);
                }
            }
        }

        float sz_in = 0;
        float sz_out = 0;

        float px = ImGui::GetCursorPosX();
        float py = ImGui::GetCursorPosY();

        for (auto it = external.cbegin();it!=external.cend();it++) {
            auto pin = NodeEditor::toPinGui(*it);

            for (auto s : pin->input_sockets()) {
                if (s->isVisible()) {
                    float name_size = ImGui::CalcTextSize((*it)->getName()).x;
                    s->draw(fw);
                    ImGui::SameLine();
                    ImGui::Text("%s",s->getName());
                    sz_in = std::max(sz_in,name_size+40);
                }
            }
        }

        ImGui::SetCursorPosY(py);
        for (auto it = external.cbegin();it!=external.cend();it++) {
            auto pin = NodeEditor::toPinGui(*it);

            for (auto s : pin->output_sockets()) {
                if (s->isVisible()) {
                    float name_size = ImGui::CalcTextSize(s->getName()).x;
                    ImGui::SetCursorPosX(px + sz - name_size - 40);

                    ImGui::Text("%s",s->getName());
                    ImGui::SameLine();
                    s->draw(fw);

                    sz_out = std::max(sz_out,name_size+40);
                }
            }
        }

        return sz_in + sz_out;
    }

    Vec2d draw_in_sofa(NodeView * fw, double x,double y,double sz_x) {
        if (m_node->isDetached()) {
            return m_in_tree.draw_in_tree(fw,x,y,sz_x);
        } else {
            // p_pos_detached.setValue(Vec2d(x+sz_x,y));

            Vec4f c(1.0,0.3,0.0,0.9);// = fw->getColor(getId());
            ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

            ed::BeginNode(m_ID);
            ed::SetNodePosition(getId(), ImVec2(x,y));

            double h_sz = drawHeader(sz_x);

            drawPins(fw);
            if (!isExpanded()) {
                double p_sz = draw_connected_external_pins(fw,sz_x);
                h_sz = std::max(h_sz,p_sz);
            }

            ImGui::Dummy(ImVec2(sz_x-10,0));
            ed::EndNode();

            ImGui::PopStyleVar();
            ed::PopStyleColor();

            float node_sz_y = ed::GetNodeSize(getId()).y;
            float py = y;

            if (isExpanded()) {
                auto &obj = m_node->getSofaObject()->object;
                auto &child = m_node->getSofaObject()->child;

                auto z_group = ed::GetNodeZPosition(getId());

                for (unsigned i=0;i<obj.size();i++) {
                    if (obj[i] == NULL) continue;
                    if (obj[i]->getClassName()=="RequiredPlugin") continue;
                    auto object = getGuiObject(obj[i].get());
                    if (!object) continue;

                    ed::SetNodeZPosition(object->getId(),z_group+1);
                    auto child_sz = object->draw_in_sofa(fw,x+15,node_sz_y+py,sz_x-15);

                    h_sz = std::max(h_sz,child_sz[0]+35);
                    py += child_sz[1] + 2;
                }

                for (unsigned i=0;i<child.size();i++) {
                    if (child[i] == NULL) continue;

                    auto node = getGuiNode(child[i].get());
                    if (!node) continue;
                    // if (node->p_detached.getValue()) continue;

                    ed::SetNodeZPosition(node->getId(),z_group+1);
                    auto child_sz = node->draw_in_sofa(fw,x+15,node_sz_y+py,sz_x-15);

                    h_sz = std::max(h_sz,child_sz[0]+15);
                    py += child_sz[1] + 2;
                }

                ImVec2 pos0(x+10,y+node_sz_y);
                ImVec2 pos_end(x+10,node_sz_y+py-5);

                auto drawList  = ImGui::GetWindowDrawList();
                // auto& editorStyle = ed::GetStyle();
                // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
                // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
                drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
            }

            p_size.beginEdit() = { sz_x, py };
            p_size.endEdit();
            return Vec2d(h_sz,node_sz_y+py-y);
        }

        auto p = ed::GetNodePosition(getId());
        m_absolute_position = Vec2d(p.x,p.y);
    }

    void resizeAction(NodeView * /*fw*/) override {}

    void menuAction(NodeView * /*fw*/) override {
        ImGui::Text("%s",getName());
        ImGui::Separator();

        // ActionMenuFactory::draw_as_tree(m_node);

        std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> sofa_entries;
        sofa::core::ObjectFactory::getInstance()->getAllEntries(sofa_entries);
        core::FactoryIterator<sofaplugin::SofaEntry>::SPtr iterator(new sofaplugin::SofaFactoryIterator(sofa_entries));

        auto parse = NamespaceMapEntries<sofaplugin::SofaEntry>::parse(iterator);
        if (auto entry = draw_menu_tree<sofaplugin::SofaEntry>("Create Sofa Object",parse, "")) {
            entry->create(m_node->getSofaObject());
        }
        if(ImGui::BeginMenu("Create Node")) {
            std::string name;
            if(ImGui::InputTextWithHint("", "Node's name", &name, ImGuiInputTextFlags_EnterReturnsTrue)) {
                if(name.empty())
                    name = "Node";
                m_node->getSofaObject()->createChild(name);
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndMenu();
        }

        if (m_node->isDetached()) {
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
    }

    void doubleClickAction(NodeView * /*fw*/) override {
        if(isExpanded()) shrink();
        else expand();
        // p_expanded.setValue(! p_expanded.getValue());
    }

    void drawTreeMenu(NodeView * ) override {
        visual::TreeViewFactory::invoke(m_node);
//        if (ImGui::TreeNodeEx(m_node->getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
//            ImGui::TreePop();
//        }
    }

    std::string getInternalDataName() { return std::string("SofaNodeRef"); }

    ed::NodeId getId() const override { return m_ID; }

    inline SofaObjectRefGui * getGuiObject(sofa::core::objectmodel::BaseObject::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssistObject(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
        return NULL;
    }

    inline SofaNodeRefGui * getGuiNode(sofa::simulation::Node::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssistNode(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);
        return NULL;
    }

    Iterable<BaseSocket> input_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        std::vector<BaseSocket*> internal_sockets;
        for (auto c : m_node->getConnectable()) {
            auto pin = NodeEditor::toPinGui(c);
            if (!pin) continue;
            for (auto o : pin->input_sockets()) {
                internal_sockets.push_back(o);
            }
        }
        if (!internal_sockets.empty())
            res.addContainer(std::move(internal_sockets));

        return res;
    }

    Iterable<BaseSocket> output_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        std::vector<BaseSocket*> internal_sockets;
        for (auto c : m_node->getConnectable()) {
            auto pin = NodeEditor::toPinGui(c);
            if (!pin) continue;
            for (auto o : pin->output_sockets()) {
                internal_sockets.push_back(o);
            }
        }
        if (!internal_sockets.empty())
            res.addContainer(std::move(internal_sockets));

        return res;
    }

    sofa::simulation::Node * getSofaNode() { return m_node->getSofaObject(); }

    const std::type_info & getOwnerType() override { return m_node->getTypeInfo(); }

    core::BaseNode::SPtr duplicate(NodeView * ) override { return NULL; }

    void renderWidget(int , NodeView * ) override {}

    core::ContainerContext * getContext() const override { return m_node->getContainerContext(); }

private:
    sofaplugin::AssistSofaNodeWrapper * m_node;
    SofaNodeRefGuiInTree m_in_tree;
};


}

