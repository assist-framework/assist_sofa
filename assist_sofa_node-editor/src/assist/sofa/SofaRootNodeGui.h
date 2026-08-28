#pragma once

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/visual/Utils.h>

namespace assist::visual {

class SofaRootNodeGui : public GeneralNodeGui, public virtual ExpandableNodeGui {
public:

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

    void renderWidget(int ,BaseNodeViewer * ) override {}

    void menuAction(BaseNodeViewer * /*fw*/) override {
        ImGui::Text("%s",m_node->getName());
        ImGui::Separator();

        // ActionMenuFactory::draw_as_tree(m_node);

        auto parse = NamespaceMapEntries<sofaplugin::SofaEntry>::parse(sofaplugin::SofaEntry::getSofaEntries());
        if (auto entry = draw_menu_tree<sofaplugin::SofaEntry>("Create Sofa Object",parse, "")) {
            entry->create(m_node->getSofaObject());
        }
        if(ImGui::BeginMenu("Create Node")) {
            std::string name;
            if(ImGui::InputTextWithHint("", "Node's name", &name, ImGuiInputTextFlags_EnterReturnsTrue)) {
                if(name.empty())
                    name = "Node";
                m_node->add_node(name.c_str());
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
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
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

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
       if (isExpanded()) shrink();//group();
       else expand();
    }

    void drawTreeMenu(BaseNodeViewer * /*fw*/) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    const char * getName() const override{
        return m_node->getName();
    }

    void deleteNode() override {

    }

    core::BaseNode::SPtr duplicate(BaseNodeViewer * ) override { return NULL; }

    double drawPins(BaseNodeViewer * fw,double sz_x) {
        float sz_out = 0;

        for (auto c : m_node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if(!data_link) continue;
            sz_out = std::max(sz_out, data_link->draw(fw,sz_x));
        }

        if (! isExpanded()) {
            float sz = draw_connected_external_pins(fw,sz_x);
            sz_out = std::max(sz_out,sz);
        }

        return sz_out;
    }

    void draw(BaseNodeViewer * fw) override {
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
        m_header_size[0] = drawHeader(fw, width);
        m_header_size[0] = std::max(drawPins(fw,width),m_header_size[0]);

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
            };
            p_size.endEdit();
        } else {
            // float sz = draw_connected_external_pins(fw,m_header_size[0]);

            p_size.beginEdit() = {
                m_header_size[0] + size_padding_x(),
                m_header_size[1] + size_padding_y()
            };
            p_size.endEdit();
        }

        show_nodes_detached(node,fw);

        auto p = ed::GetNodePosition(getId());
        m_absolute_position = Vec2d(p.x,p.y);
    }

    void draw_sofa_rectangle(BaseNodeViewer * /*fw*/,float sz_x,float sz_y) {
        Vec2d const& position = p_position.getValue();
        ImVec2 pos(position[0], position[1] + ed::GetNodeSize(getId()).y);

        ImVec2 posHeader = pos;

        double w = sz_x + 15;
        double h = sz_y + 5;
        ImVec2 size_resize(w ,h );

        auto drawList  = ImGui::GetWindowDrawList();
        auto& editorStyle = ed::GetStyle();
        // drawList->AddRectFilled(posHeader,posHeader + size_resize,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
        drawList->AddRect(posHeader,posHeader + size_resize,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,3.0,0);
    }

    void show_nodes_detached(sofaplugin::SofaRoot * node,BaseNodeViewer * fw) {
        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            if (node) node->draw_detached(fw);
        }
    }

    float show_nodes_in_sofa(sofaplugin::SofaRoot * node,BaseNodeViewer * fw) {
        Vec2d const& pos = p_position.getValue();
        double width = p_size.getValue()[0];

        double sz_x=0.0;
        float px = pos[0];
        float py = pos[1] + ed::GetNodeSize(getId()).y + 5;

        auto z_group = ed::GetNodeZPosition(getId());

        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            auto node_sz = object->draw_in_sofa(fw,px,py,width - size_padding_x(),0);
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
            auto node_sz = node->draw_in_sofa(fw,px,py,width  - size_padding_x(),0);

            sz_x = std::max(sz_x,node_sz[0]);
            py+=node_sz[1]+2;
        }


        return sz_x;
    }

    float drawHeader(BaseNodeViewer * , float size) override {
        return doDrawHeader(size, m_node->getName(), "SofaRoot");
    }

    SofaObjectRefGui * getGuiObject(sofa::core::objectmodel::BaseObject * obj) const {
        auto sofa_assist = sofaplugin::toAssistObject(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
        return NULL;
    }

    SofaNodeRefGui * getGuiNode(sofa::simulation::Node * obj) const {
        auto sofa_assist = sofaplugin::toAssistNode(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);
        return NULL;
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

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

    void find_external(sofaplugin::AssistSofaNodeWrapper * node, std::unordered_set<core::BaseConnectable*> & external) {
        for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
            auto assist = sofaplugin::toAssistObject(node->getSofaObject()->object[i].get());
            if (assist == NULL) continue;

            for (auto c : assist->getConnectable()) {
                auto pin = NodeEditor::toPinGui(c);
                if (pin->isVisible()) external.insert(c);
            }
        }

        for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
            auto assist = sofaplugin::toAssistNode(node->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isDetached()) continue;
            find_external(assist,external);
        }
    }

    float draw_connected_external_pins(BaseNodeViewer * fw, double sz) {
        std::unordered_set<core::BaseConnectable*> external;
        find_external(m_node,external);
        // for (auto n : core::Context::getRootContext()->getNodes()) {
        //     for (auto conn : n->getConnections()) {
        //         if (m_node->isChild(conn->first->getConnectableOwner()) && ! m_node->isChild(conn->second->getConnectableOwner())) {
        //             add_external(external,conn->first);
        //         } else if (! m_node->isChild(conn->first->getConnectableOwner()) && m_node->isChild(conn->second->getConnectableOwner())) {
        //             add_external(external,conn->second);
        //         }
        //     }
        // }

        double sz_in = 0;
        double sz_out = 0;

        float px = ImGui::GetCursorPosX();
        float py = ImGui::GetCursorPosY();

        for (auto it = external.cbegin();it!=external.cend();it++) {
            auto pin = NodeEditor::toPinGui(*it);

            for (auto s : pin->input_sockets()) {
                if (s->isForcedVisible()) {
                    double name_size = ImGui::CalcTextSize((*it)->getName()).x;
                    s->draw(fw);
                    ImGui::SameLine();
                    ImGui::Text("%s",s->getName());
                    sz_in = std::max(sz_in,name_size+PIN_ICON_SIZE);
                }
            }
        }

        ImGui::SetCursorPosY(py);
        for (auto it = external.cbegin();it!=external.cend();it++) {
            auto pin = NodeEditor::toPinGui(*it);

            for (auto s : pin->output_sockets()) {
                if (s->isForcedVisible()) {
                    auto name_size = ImGui::CalcTextSize(s->getName());

                    float pin_y = ImGui::GetCursorPosY();

                    ImGui::SetCursorPosY(pin_y + (PIN_ICON_SIZE - name_size.y)/2);
                    ImGui::SetCursorPosX(px + sz - name_size.x - PIN_ICON_SIZE - size_padding_x());
                    ImGui::Text("%s",s->getName());

                    ImGui::SetCursorPosX(px + sz - PIN_ICON_SIZE - size_padding_x());
                    ImGui::SetCursorPosY(pin_y);
                    s->draw(fw);

                    sz_out = std::max(sz_out,(double) name_size.x+PIN_ICON_SIZE);
                }
            }
        }
        ImGui::Dummy(ImVec2(0,0));

        return sz_in + sz_out;
    }

private:
    sofaplugin::SofaRoot * m_node;
    ed::NodeId m_ID;
    
    std::set<core::BaseConnectable*> m_export;

};


}

