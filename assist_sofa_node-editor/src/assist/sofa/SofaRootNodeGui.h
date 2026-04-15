#pragma once

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/visual/Utils.h>

namespace assist::visual {

class SofaRootNodeGui : public GeneralNodeGui, public ExpandableNodeGui {
public:

    typedef std::shared_ptr<SofaRootNodeGui> SPtr;
    typedef std::weak_ptr<SofaRootNodeGui> WPtr;

    // Params<bool> p_expanded;
    // Params<bool> d_force_sofa_pins;

    SofaRootNodeGui(sofaplugin::SofaRoot * node)
    : GeneralNodeGui(node)
    // , p_expanded(_init(false,"expanded",""))
    // , d_force_sofa_pins(_init(true,"force_sofa_pin","Force display sofa pins when connected"))
    , m_node(node)
    , m_ID(this)
    {}

    inline ed::NodeId getId() const override { return m_ID; }

    void renderWidget(int ,NodeView * ) override {}

    void menuAction(NodeView * /*fw*/) override {
        auto node = m_node;
        if (!node) return;

        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",node->getName());
            ImGui::Separator();

            // ActionMenuFactory::draw_as_tree(m_node);

            std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> sofa_entries;
            sofa::core::ObjectFactory::getInstance()->getAllEntries(sofa_entries);
            core::FactoryIterator<sofaplugin::SofaEntry>::SPtr iterator(new sofaplugin::SofaFactoryIterator(sofa_entries));

            auto parse = NamespaceMapEntries<sofaplugin::SofaEntry>::parse(iterator);
            if (auto entry = draw_menu_tree<sofaplugin::SofaEntry>("Create Sofa Object",parse, "")) {
                entry->create(node->getSofaObject());
            }
            if(ImGui::BeginMenu("Create Node")) {
                std::string name;
                if(ImGui::InputTextWithHint("", "Node's name", &name, ImGuiInputTextFlags_EnterReturnsTrue)) {
                    if(name.empty())
                        name = "Node";
                    m_node->createChild(name);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndMenu();
            }

            static char s_filter[256];
            ImGui::InputText("Filter", s_filter, 256);
            auto filter = visual::to_lower(s_filter);

            if(ImGui::TreeNode("Pins")) {
                for (auto c : m_node->getConnectable()) {
                    if (!filter.empty()) {
                        auto match = visual::to_lower(c->getName()).find(filter) != std::string::npos;
                        if (!match) continue;
                    }
                    auto pin = NodeEditor::toPinGui(c);


                    ImGui::PushID(c);
                    bool b = pin->isVisible();
                    if (ImGui::Checkbox(c->getName(), &b)) {
                        pin->setVisible(b);
                    }

                    ImGui::PopID();
                }
                ImGui::TreePop();
            }

            ImGui::EndPopup();
        }
    }

    void get_links(std::vector<LinkGui*> & links) override {
        sofaplugin::SofaRoot * node = m_node;
        if (!node) return;

        sofa::simulation::Node * sofa_root = node->getSofaObject();

        for (auto c : node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if (!data_link) continue;
            data_link->get_links(links);
        }

        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i]==NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;

            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            object->get_links(links);
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->get_links(links);
        }
    }

    void doubleClickAction(NodeView * /*fw*/) override {
       if (isExpanded()) shrink();//group();
       else expand();
    }

    void drawTreeMenu(NodeView * /*fw*/) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    const char * getName() const override{
        return m_node->getName();
    }

    void deleteNode() override {

    }

    core::BaseNode::SPtr duplicate(NodeView * ) override { return NULL; }

    void drawPins(NodeView * fw) {
    //    ImGui::Spacing();
        ImVec2 size(p_size.getValue()[0] - size_padding_x(), p_size.getValue()[1]);

        float sz_out = 0;

        double py = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0,0));

        for (auto c : m_node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if(!data_link) continue;
            sz_out = std::max(sz_out, data_link->draw(fw,size.x));
        }

        double sizeX = sz_out;
        double sizeY = ImGui::GetCursorPosY() - py;

        m_header_size[0] = std::max(m_header_size[0],sizeX);
        m_header_size[1] += sizeY + size_padding_y();
    }

    void draw(NodeView * fw) override {
        sofaplugin::SofaRoot * node = m_node;
        if (!node) return;

        Vec2d const& pos = p_position.getValue();
        double width = p_size.getValue()[0];

        Vec4f c(1.0,0.3,0.0,0.9);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);


        ed::BeginNode(getId());
        ed::SetNodePosition(getId(), ImVec2(pos[0], pos[1]));

        auto posc = ImGui::GetCursorPos();
        m_header_size[0] = drawHeader(width);
        drawPins(fw);//,node,node_param.size[0]-size_padding_x());

        if (! isExpanded()) {
            float sz = draw_connected_external_pins(fw,width);
            m_header_size[0] = std::max((float) m_header_size[0],sz-16);
        }

        m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

        ImGui::Dummy(ImVec2(width-size_padding_x(),0));
        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        if (isExpanded()) {
            float py = ImGui::GetCursorPosY();
            float child_sz = show_nodes_in_sofa(node,fw);
            draw_sofa_rectangle(fw,child_sz,ImGui::GetCursorPosY()-py);

            p_size.beginEdit() = {
                std::max(m_header_size[0],(double) child_sz) + size_padding_x(),
                ImGui::GetCursorPosY() - posc.y + size_padding_y()
            }; p_size.endEdit();
        } else {
            // float sz = draw_connected_external_pins(fw,m_header_size[0]);

            p_size.beginEdit() = {
                m_header_size[0] + size_padding_x(),
                m_header_size[1] + size_padding_y()
            }; p_size.endEdit();
        }

        show_nodes_detached(node,fw);
        m_absolute_position = ed::GetNodePosition(getId());
    }

    void draw_sofa_rectangle(NodeView * /*fw*/,float sz_x,float sz_y) {
        Vec2d const& position = p_position.getValue();
        ImVec2 pos(position[0], position[1] + ed::GetNodeSize(getId()).y);

        ImVec2 posHeader = pos;

        double w = sz_x + 15;
        double h = sz_y + 5;
        ImVec2 size_resize(w ,h );

        auto drawList  = ImGui::GetWindowDrawList();
        auto& editorStyle = ed::GetStyle();
        // drawList->AddRectFilled(posHeader,posHeader + size_resize,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
        drawList->AddRect(posHeader,posHeader + size_resize,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,3);
    }

    void show_nodes_detached(sofaplugin::SofaRoot * node,NodeView * fw) {
        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->draw_detached(fw);
        }
    }

    float show_nodes_in_sofa(sofaplugin::SofaRoot * node,NodeView * fw) {
        Vec2d const& pos = p_position.getValue();
        double width = p_size.getValue()[0];

        double sz_x=0.0;
        float px = pos[0] + 5;
        float py = pos[1] + ed::GetNodeSize(getId()).y + 5;

        auto z_group = ed::GetNodeZPosition(getId());

        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            auto node_sz = object->draw_in_sofa(fw,px,py,width-size_padding_x());
            ed::SetNodeZPosition(object->getId(),z_group+1);

            sz_x = std::max(sz_x,node_sz[0]);
            py+=node_sz[1]+2;
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (!node) continue;

            ed::SetNodeZPosition(node->getId(),z_group+1);
            auto node_sz = node->draw_in_sofa(fw,px,py,width-size_padding_x());

            sz_x = std::max(sz_x,node_sz[0]);
            py+=node_sz[1]+2;
        }


        return sz_x;
    }

    float drawHeader(float size) override {
        // sofaplugin::SofaRoot * node = m_node;
        if (!m_node) return 0.0;
        return doDrawHeader(size, m_node->getName(), "SofaRoot");
    }

    SofaObjectRefGui::SPtr getGuiObject(sofa::core::objectmodel::BaseObject::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssistObject(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
        return NULL;
    }

    SofaNodeRefGui::SPtr getGuiNode(sofa::simulation::Node::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssistNode(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist->getSofaObject(),m_node);
        return NULL;
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

    Iterable<BaseSocket> input_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        sofa::simulation::Node * sofa_root = m_node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            res.add(object->input_sockets());
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            if (! node->p_detached.getValue()) {
                res.add(node->input_sockets());
            }
        }

        // std::vector<BaseSocket*> internal_sockets;
        // for (auto c : m_node->getConnectable()) {
        //     auto pin = NodeEditor::toPinGui(c);
        //     if (!pin) continue;
        //     for (auto o : pin->input_sockets()) {
        //         internal_sockets.push_back(o);
        //     }
        // }
        // if (!internal_sockets.empty())
        //     res.addContainer(std::move(internal_sockets));

        return res;
    }

    Iterable<BaseSocket> output_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        sofa::simulation::Node * sofa_root = m_node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            res.add(object->output_sockets());
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            if (! node->p_detached.getValue()) {
                res.add(node->output_sockets());
            }
        }

        // std::vector<BaseSocket*> internal_sockets;
        // for (auto c : m_node->getConnectable()) {
        //     auto pin = NodeEditor::toPinGui(c);
        //     if (!pin) continue;
        //     for (auto o : pin->output_sockets()) {
        //         internal_sockets.push_back(o);
        //     }
        // }
        // if (!internal_sockets.empty())
        //     res.addContainer(std::move(internal_sockets));

        return res;
    }

/*
 *
    // void gather_sockets(std::vector<BaseSocket*> & sockets) const override {
    //     gather_sofa_sockets(sockets);

    //     if (auto node = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
    //         for(auto* o : node->getDataOuts()) {
    //             if(auto * pin = NodeEditor::toPinGui<DataOutPin>(o))
    //                 pin->gather_sockets(sockets);
    //         }
    //         for(auto* o : node->getLinks()) {
    //             if(auto * pin = NodeEditor::toPinGui(o))
    //                 pin->gather_sockets(sockets);
    //         }
    //     }
    // }

    // void gather_sofa_sockets(std::vector<BaseSocket*> & sockets) const {
    //     sofa::simulation::Node * sofa_root = m_node->getSofaObject();
    //     auto &obj = sofa_root->object;
    //     for (unsigned i=0;i<obj.size();i++) {
    //         if (obj[i] == NULL) continue;
    //         auto object = getGuiObject(obj[i].get());
    //         if (!object) continue;

    //         object->gather_sockets(sockets);
    //     }

    //     auto &child = sofa_root->child;
    //     for (unsigned i=0;i<child.size();i++) {
    //         if (child[i] == NULL) continue;
    //         auto node = getGuiNode(child[i].get());
    //         if (!node) continue;
    //         if (! node->p_detached.getValue())
    //             node->gather_sockets(sockets);
    //     }
    // }
*/


    bool is_internal_socket(BaseSocket* s, const std::vector<BaseSocket*> & sockets) {
        for (unsigned i=0;i<sockets.size();i++) {
            if (sockets[i] == s) return true;
        }
        return false;
    }

    float draw_connected_external_pins(NodeView * fw, double sz) {
        std::vector<BaseSocket*> sockets;
        for (auto s : input_sockets()) sockets.push_back(s);
        for (auto s : output_sockets()) sockets.push_back(s);

        std::set<BaseSocket*> external_sockets;
        for (unsigned i=0;i<fw->getLinks().size();i++) {
            auto * link = fw->getLinks()[i];

            if (  is_internal_socket(link->getInputSocket(),sockets) &&
                ! is_internal_socket(link->getOutputSocket(),sockets)) {
                external_sockets.insert(link->getInputSocket());
            }

            if (! is_internal_socket(link->getInputSocket(),sockets) &&
                  is_internal_socket(link->getOutputSocket(),sockets)) {
                external_sockets.insert(link->getOutputSocket());
            }
        }

        float sz_in = 0;
        float sz_out = 0;

        float px = ImGui::GetCursorPosX();
        float py = ImGui::GetCursorPosY();

        for (auto it = external_sockets.cbegin();it!=external_sockets.cend();it++) {
            if ((*it)->type()) continue;

            if ((*it)->isVisible()) {
                float name_size = ImGui::CalcTextSize((*it)->getName()).x;
                (*it)->draw(fw);
                ImGui::SameLine();
                ImGui::Text("%s",(*it)->getName());
                sz_in = std::max(sz_in,name_size+40);
            }
        }

        ImGui::SetCursorPosY(py);
        for (auto it = external_sockets.cbegin();it!=external_sockets.cend();it++) {
            if (! (*it)->type()) continue;

            if ((*it)->isVisible()) {
                float name_size = ImGui::CalcTextSize((*it)->getName()).x;
                ImGui::SetCursorPosX(px + sz - name_size - 40);

                ImGui::Text("%s",(*it)->getName());
                ImGui::SameLine();
                (*it)->draw(fw);

                sz_out = std::max(sz_out,name_size+40);
            }
        }

        return sz_in + sz_out;
    }

    const std::type_info & getOwnerType() override { return m_node->getTypeInfo(); }

private:
    sofaplugin::SofaRoot * m_node;
    ed::NodeId m_ID;
    
    std::set<core::BaseConnectable*> m_export;

protected:


};


}

