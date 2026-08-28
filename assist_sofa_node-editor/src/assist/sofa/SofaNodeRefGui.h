#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/visual/Utils.h>
#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>

namespace assist::visual {

class SofaNodeRefGui : public virtual BaseNodeGui, public virtual ExpandableNodeGui {
public:

    Params<bool> p_detached;

    SofaNodeRefGui(sofaplugin::AssistSofaNodeWrapper * node)
    : BaseNodeGui()
    , ExpandableNodeGui()
    , p_detached(_init("detached","Draw node detached"))
    , m_node(node)
    , m_in_tree(this) {
        p_detached.add_callback([this](){
            p_size.setValue({0,0});
            m_header_size = {0,0};
            m_node->setDetached(p_detached.getValue());
        });

        for (auto c : node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if (!data_link) continue;
            data_link->setVisible(false);
        }
    }

    virtual ~SofaNodeRefGui() { }

    const std::type_info & getOwnerType() override { return typeid(*m_node); }

    const char * getName() const override { return m_node->getName(); }

    void deleteNode() override {}

    void get_links(std::unordered_set<LinkGui*> & links) override {

        if (auto pc = dynamic_cast<core::ParamsContainer*>(m_node)) {
            for (auto p : pc->getParams()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        if (auto pc = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
            for (auto p : pc->getLinks()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }

            for (auto p : pc->getDataIn()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }

            for (auto p : pc->getDataOut()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        if (auto* tc = dynamic_cast<core::BaseLocalTask*>(m_node)) {
            for (auto p : tc->getOutputSignals()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        if (auto* tc = dynamic_cast<core::TaskContainer*>(m_node)) {
            for (auto p : tc->getTasks()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        auto &obj = m_node->getSofaObject()->object;
        auto &child = m_node->getSofaObject()->child;

        for (auto c : m_node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if (!data_link) continue;
            data_link->get_links(links);
        }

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
    }

    double drawPins(BaseNodeViewer * fw,double sz_x) {
        // auto res = core::makeMultiIterable<NodePinGui>();

        // res.addTransform(m_node->getSofaObject()->getDataFields(),[](auto p) {
        //     return NodeEditor::toPinGui(sofaplugin::toAssistData(p));
        // });

        // if (auto pc = dynamic_cast<core::ParamsContainer*>(m_node))
        //     res.addTransform(pc->getParams(),[](auto l) { return NodeEditor::toPinGui(l); });

        // if (auto pc = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
        //     res.addTransform(pc->getLinks(),[](auto l) { return NodeEditor::toPinGui(l); });
        //     res.addTransform(pc->getDataIn(),[](auto p) { return NodeEditor::toPinGui(p); });
        //     res.addTransform(pc->getDataOut(),[](auto p) { return NodeEditor::toPinGui(p); });
        // }

        // // if (auto* tc = dynamic_cast<core::BaseLocalTask*>(m_node))
        // //     res.addTransform(tc->getOutputSignals(),[](auto l) { return NodeEditor::toPinGui(l); });

        // if (auto* tc = dynamic_cast<core::TaskContainer*>(m_node))
        //     res.addTransform(tc->getTasks(),[](auto l) { return NodeEditor::toPinGui(l); });

        // double width = NodeEditor::drawPins(fw,std::move(res),sz_x);

        // if (!isExpanded()) {
        //     width = std::max(draw_connected_external_pins(fw,sz_x),width);
        // }

        // return width;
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
        Vec2d pos = p_position.getValue();
        double sz_x = p_size.getValue()[0];

        Vec4f c(0.9,0.2,0.0,0.7);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);
        ed::SetNodePosition(getId(), ImVec2(pos[0], pos[1]));

        ImVec2 posc = ImGui::GetCursorPos();
        m_header_size[0] = doDrawHeader(sz_x, getName());
        m_header_size[0] = std::max(m_header_size[0],drawPins(fw,sz_x));
        m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

        ImGui::Dummy(ImVec2(sz_x,0));

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        float node_sz_y = ed::GetNodeSize(getId()).y;
        float py = pos[1];

        if (isExpanded()) {
            double h_sz = m_header_size[0];

            auto &obj = m_node->getSofaObject()->object;
            auto &child = m_node->getSofaObject()->child;

            auto z_group = ed::GetNodeZPosition(getId());

            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getGuiObject(obj[i].get());
                if (!object) continue;

                auto child_sz = object->draw_in_sofa(fw,pos[0],node_sz_y+py,sz_x,0);
                ed::SetNodeZPosition(object->getId(),z_group+1);

                h_sz = std::max(h_sz,child_sz[0]);
                py += child_sz[1] + 2;
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getGuiNode(child[i].get());
                if (!node) continue;
                // if (node->p_detached.getValue()) continue;

                ed::SetNodeZPosition(node->getId(),z_group+1);
                auto child_sz = node->draw_in_sofa(fw,pos[0],node_sz_y+py,sz_x,0);

                h_sz = std::max(h_sz,child_sz[0]);
                py += child_sz[1] + 2;
            }

            ImVec2 pos0(pos[0],pos[1]+node_sz_y);
            ImVec2 pos_end(pos[0]+sz_x+size_padding_x(),node_sz_y+py);

            auto drawList  = ImGui::GetWindowDrawList();
             auto& editorStyle = ed::GetStyle();
            // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
            // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
//            drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
            drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,3.0,0);

            m_header_size[0] = std::max(m_header_size[0],h_sz);
        }

        // m_header_size[0] = h_sz;
        p_size.setValue({m_header_size[0],ImGui::GetCursorPosY() - posc.y});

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

    void draw_detached(BaseNodeViewer * fw) {
        if (! m_node->isDetached()) return;
        draw(fw);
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

    double draw_connected_external_pins(BaseNodeViewer * fw, double sz) {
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

    Vec2d draw_in_sofa(BaseNodeViewer * fw, double x,double y,double sz_x,double inc) {
        if (m_node->isDetached()) {
            return m_in_tree.draw_in_tree(fw,x,y,sz_x-inc);
        } else {
            // p_pos_detached.setValue(Vec2d(x+sz_x,y));

            Vec4f c(1.0,0.3,0.0,0.9);// = fw->getColor(getId());
            ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

            ed::BeginNode(m_ID);
            ed::SetNodePosition(getId(), ImVec2(x+inc,y));

            double h_sz = doDrawHeader(sz_x-inc, getName());
            h_sz = std::max(h_sz,drawPins(fw,sz_x-inc + size_padding_x()));

            ImGui::Dummy(ImVec2(sz_x-inc,0));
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
                    auto child_sz = object->draw_in_sofa(fw,x,node_sz_y+py,sz_x,inc+15);

                    h_sz = std::max(h_sz,child_sz[0]);
                    py += child_sz[1] + 2;
                }

                for (unsigned i=0;i<child.size();i++) {
                    if (child[i] == NULL) continue;

                    auto node = getGuiNode(child[i].get());
                    if (!node) continue;
                    // if (node->p_detached.getValue()) continue;

                    ed::SetNodeZPosition(node->getId(),z_group+1);
                    auto child_sz = node->draw_in_sofa(fw,x,node_sz_y+py,sz_x-inc,inc+15);

                    h_sz = std::max(h_sz,child_sz[0]);
                    py += child_sz[1] + 2;
                }

                ImVec2 pos0(x+inc+5,y+node_sz_y);
                ImVec2 pos_end(x+inc+5,node_sz_y+py-5);

                auto drawList  = ImGui::GetWindowDrawList();
                // auto& editorStyle = ed::GetStyle();
                // drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
                // drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
                drawList->AddLine(pos0,pos_end,ImColor(200, 200, 200, 255),5.0);
            }

            p_size.beginEdit() = { sz_x-inc, py };
            p_size.endEdit();
            return Vec2d(h_sz,node_sz_y+py-y);
        }

        auto p = ed::GetNodePosition(getId());
        m_absolute_position = Vec2d(p.x,p.y);
    }

    void resizeAction(BaseNodeViewer * /*fw*/) override {}

    void menuAction(BaseNodeViewer * /*fw*/) override {
        ImGui::Text("%s",getName());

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

        ImGui::Separator();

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

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
        if(isExpanded()) shrink();
        else expand();
    }

    void drawTreeMenu(BaseNodeViewer * ) override {
        visual::TreeViewFactory::invoke(m_node);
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

    core::BaseNode::SPtr duplicate(BaseNodeViewer * ) override { return NULL; }

    void renderWidget(int , BaseNodeViewer * ) override {}

    core::ContainerContext * getContext() const override { return m_node->getContainerContext(); }

private:
    sofaplugin::AssistSofaNodeWrapper * m_node;


    class SofaAttachedPlaceHolder : public NodeActionGui, public core::InternalData {
    public:

        SofaAttachedPlaceHolder(SofaNodeRefGui * parent)
        : m_parent(parent)
        , m_ID(this)
        {}

        void dragAction(BaseNodeViewer * /*fw*/, Vec2d ) override {}

        void resizeAction(BaseNodeViewer * /*fw*/) override {}

        void menuAction(BaseNodeViewer * /*fw*/) override {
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

        void doubleClickAction(BaseNodeViewer * /*fw*/) override {
            ed::ClearSelection();
            ed::SelectNode(m_parent->getId());
            ed::NavigateToSelection(false);
        }

        // void showInsight(std::chrono::system_clock::time_point &, void *&) override {

        // }

        void drawTreeMenu(BaseNodeViewer * ) override {
            visual::TreeViewFactory::invoke(m_parent->m_node);
        }

        Vec2d draw_in_tree(BaseNodeViewer * /*fw*/, double x,double y,double sz_x) {
            ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(0.6,0.1,0.0,0.9));
            // ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

            float h_y_sz = ImGui::GetCursorPosY();

            ed::BeginNode(m_ID);
            ed::SetNodePosition(getId(), ImVec2(x,y));
            ImGui::Dummy(ImVec2(sz_x,0));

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

    SofaAttachedPlaceHolder m_in_tree;
};


}

