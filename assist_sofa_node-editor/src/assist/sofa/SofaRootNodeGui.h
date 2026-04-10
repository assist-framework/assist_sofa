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


    core::BaseNode * getNode() const override { return m_node; }

    // bool isExpanded() const { return p_expanded.getValue(); }

    // void group() { p_expanded.setValue(false); }

    // void expand() { p_expanded.setValue(true); }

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

            static char s_filter[256];
            ImGui::InputText("Filter", s_filter, 256);
            auto filter = visual::to_lower(s_filter);

            if(ImGui::TreeNode("Pins")) {
                for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                    if (!filter.empty()) {
                        auto match = visual::to_lower((*it)->getName()).find(filter) != std::string::npos;
                        if (!match) continue;
                    }
                    auto c = sofaplugin::toAssistData(*it);

                    auto pin = NodeEditor::toPinGui(c);

                    // if(pin->is_forced_visible)
                    //     ImGui::BeginDisabled();

                    ImGui::PushID(c);
                    bool b = pin->isVisible();
                    if (ImGui::Checkbox(c->getName(), &b)) {
                        pin->setVisible(b);
                    }

                    ImGui::PopID();

                    // if(pin->is_forced_visible)
                    //     ImGui::EndDisabled();

                    // bool exported = m_show_sofa.contains(c);
                    // if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                    //     if (exported) m_show_sofa.insert(c);
                    //     else m_show_sofa.erase(c);
                    // }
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

        for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
            core::BaseDataOut * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            data_link->get_links(links);
        }

        for (auto it=node->getLinks().cbegin();it!=node->getLinks().cend();it++) {
            core::BaseLink * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            data_link->get_links(links);
        }

        // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        //     core::BaseSignalIn * link = *it;
        //     NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        //     data_link->update_links();
        // }

//        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
//            core::BaseSignalOut * link = *it;
//            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
//            data_link->get_links(links);
//        }
    }

    void doubleClickAction(NodeView * /*fw*/) override {
       if (isExpanded()) shrink();//group();
       else expand();
    }

    // void resizeAction(NodeView * /*fw*/) override {
        //    ImGuiIO& io = ImGui::GetIO();

        //    auto it=m_params.find(fw->getContextId());
        //    if (it == m_params.cend()) return;
        //    ContextParam & params = it->second;

        //    Vec2d & pos = params.position;
        //    Vec2d & size = params.size;
        //    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

        //    if (m_click_time!=io.MouseClickedTime[0]) {
        //        ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
        //        const int CLICK_THRESHOLD = 5;

        //        ed::NodeId resize_id(&m_resize);
        //        ImVec2 nodePos = ed::GetNodePosition(resize_id);
        //        ImVec2 nodeSize = ed::GetNodeSize(resize_id);

        //        m_resizing[0] = fabs(mouse_click_pos[0]-nodePos[0])<CLICK_THRESHOLD;
        //        m_resizing[1] = fabs(mouse_click_pos[1]-nodePos[1])<CLICK_THRESHOLD;
        //        m_resizing[2] = fabs(mouse_click_pos[0]-(nodePos[0]+nodeSize[0]))<CLICK_THRESHOLD;
        //        m_resizing[3] = fabs(mouse_click_pos[1]-(nodePos[1]+nodeSize[1]))<CLICK_THRESHOLD;
        //        m_click_time = io.MouseClickedTime[0];
        //    }

        //    if (m_resizing[0]) {
        //        size[0] = pos[0] - mouse_pos[0]  + size[0];
        //        pos = Vec2d(mouse_pos[0],pos[1]);
        //    }

        //    if (m_resizing[1]) {
        //        size[1] = pos[1] - mouse_pos[1] + size[1];
        //        pos = Vec2d(pos[0],mouse_pos[1]);
        //    }

        //    if (m_resizing[2]) {
        //        size[0] = mouse_pos[0] - pos[0];
        //    }

        //    if (m_resizing[3]) {
        //        size[1] = mouse_pos[1] - pos[1];
        //    }

        //    if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
        //    if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];
    // }

    // void fit_size_to_childs(NodeView * fw) {
    //     auto node = m_node.lock();
    //     if (!node) return;

    //     ContextParam & node_param = m_params[fw->getContextId()];
    //     Vec2d g_pos = node_param.position;
    //     Vec2d max_pos = node_param.position;

    //     std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    //     for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
    //         auto gui = NodeGuiFactory::create(*it);
    //         if (gui==NULL) continue;

    //         auto pos = gui->getPosition(fw->getContextId());
    //         auto sz = gui->getSize(fw->getContextId());

    //         if (g_pos[0]>pos[0]-10) g_pos[0] = pos[0]-10;
    //         if (g_pos[1]>pos[1]-node_param.header_size[1]) g_pos[1] = pos[1] - node_param.header_size[1];
    //         if (max_pos[0] < pos[0]+sz[0]+40) max_pos[0] = pos[0]+sz[0]+40;
    //         if (max_pos[1] < pos[1]+sz[1]+30) max_pos[1] = pos[1]+sz[1]+30;
    //     }

    //     node_param.position = g_pos;
    //     node_param.size = max_pos - g_pos;
    //     //    if (maxsz[0]>node_param.size[0]) node_param.size[0] = maxsz[0];
    //     //    if (maxsz[1]>node_param.size[1]-node_param.header_size[1]) node_param.size[1] = maxsz[1]+node_param.header_size[1]+30;
    // }

    // void translate(const Vec2d & t) override {
    //     auto node = m_node;
    //     if (!node) return;

    //     auto & params = m_params[cid];
    //     params.position += t;

    //     // std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    //     // for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
    //     //     auto gui = NodeGuiFactory::create(*it);
    //     //     if (gui==NULL) continue;

    //     //     Vec2d translation = t;

    //     //     //        Vec2d pos = gui->getPosition(cid);
    //     //     //        if (pos[0]+t[0]<params.position[0]+10) translation[0] = 0;
    //     //     //        if (pos[1]+t[1]<params.position[1]+params.header_size[1]+10) translation[1] = 0;

    //     //     gui->translate(cid,translation);
    //     // }
    // }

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

        ImVec2 posc = ImGui::GetCursorPos();

        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;
        float sz_task = 0;

        double py = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0,0));

        auto * link_container = dynamic_cast<core::BaseLinkContainer*>(m_node);
        auto * task_container = dynamic_cast<core::TaskContainer*>(m_node);
        auto * data_node = dynamic_cast<core::BaseDataNode*>(m_node);


        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto data_link = NodeEditor::toPinGui(sofaplugin::toAssistData(*it));
            if(!data_link) continue;
            sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
        }

        ///PARAMS
        if(link_container && fw->show_data_links()) {
            for (auto param : m_node->getParams()){
                auto data_link = NodeEditor::toPinGui(param->getConnectable());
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
            node->draw(fw);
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

    // float drawGroupedPins(NodeView * fw, double sz_x) override {
    //     sofaplugin::SofaRoot * sofa_root = m_node;
    //     if (! sofa_root) return 0.0;

    //     m_external_pins.clear_pins();
    //     for (auto c = sofa_root->getConnectableIterator();! c->end();c->next()) {
    //         auto gui_pin = c->get()->internalData().get<NodePinGui>();
    //         if (! gui_pin) continue;

    //         if (gui_pin->getInputLinks().size()) m_external_pins.addPinInput(gui_pin.get());
    //         if (gui_pin->getOutputLinks().size()) m_external_pins.addPinOut(gui_pin.get());
    //     }

    //     double root_size = m_external_pins.draw(fw,sofa_root->getName(),sz_x);
    //     m_header_size[0] = std::max(m_header_size[0],root_size);

    //     drawChildGroupedPins(fw,sz_x);

    //     return m_header_size[0];
    //     return 0.0;
    // }

    // void drawChildGroupedPins(NodeView * fw, double sz_x) {
    //     sofaplugin::SofaRoot * sofa_root = m_node;
    //     if (! sofa_root) return;

    //     auto &obj = sofa_root->getSofaObject()->object;
    //     auto &child = sofa_root->getSofaObject()->child;

    //     float childs_width = 0.0;
    //     for (unsigned i=0;i<obj.size();i++) {
    //         if (obj[i] == NULL) continue;
    //         if (obj[i]->getClassName()=="RequiredPlugin") continue;
    //         auto object = getGuiObject(obj[i].get());
    //         childs_width = std::max(childs_width,object->drawGroupedPins(fw,sz_x));
    //     }

    //     for (unsigned i=0;i<child.size();i++) {
    //         if (child[i] == NULL) continue;
    //         auto node = getGuiNode(child[i].get());
    //         if (!node) continue;
    //         if (node->p_detached.getValue()) continue;
    //         childs_width = std::max(childs_width,node->drawGroupedPins(fw,sz_x));
    //     }

    //     m_header_size[0] = std::max(m_header_size[0],(double)childs_width);
    // }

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
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);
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

        for (auto c : m_node->getConnectable()) {
            if (auto pin = NodeEditor::toPinGui(c)) {
                res.add(pin->input_sockets());
            }
        }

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

        for (auto c : m_node->getConnectable()) {
            if (auto pin = NodeEditor::toPinGui(c)) {
                res.add(pin->output_sockets());
            }
        }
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

