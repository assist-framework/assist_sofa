#pragma once

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/visual/Utils.h>

namespace assist::visual {

class SofaRootNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<SofaRootNodeGui> SPtr;
    typedef std::weak_ptr<SofaRootNodeGui> WPtr;

    Params<bool> p_expanded;

    SofaRootNodeGui(sofaplugin::SofaRoot * node)
    : p_expanded(initParams(&p_expanded,false,"expanded",""))
    , m_node(node)
    , m_ID(this)
    {}


    sofaplugin::SofaRoot * getNode() { return m_node; }

    bool isExpanded() const { return p_expanded.getValue(); }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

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
            object->get_links(links);
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            node->get_links(links);
        }

        for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
            core::BaseDataOut * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            data_link->get_links(links);
        }

        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            data_link->get_links(links);
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            data_link->get_links(links);
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut * link = *it;
            auto data_link = NodeEditor::toPinGui(link);
            data_link->get_links(links);
        }

        for (auto it=node->getDataListInputs().cbegin();it!=node->getDataListInputs().cend();it++) {
            core::BaseDataListInput * link = *it;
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
       if (isExpanded()) group();
       else expand();
    }

    void resizeAction(NodeView * /*fw*/) override {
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
    }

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

    void translate(const std::string & cid,const Vec2d & t) override {
        auto node = m_node;
        if (!node) return;

        auto & params = m_params[cid];
        params.position += t;

        // std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
        // for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        //     auto gui = NodeGuiFactory::create(*it);
        //     if (gui==NULL) continue;

        //     Vec2d translation = t;

        //     //        Vec2d pos = gui->getPosition(cid);
        //     //        if (pos[0]+t[0]<params.position[0]+10) translation[0] = 0;
        //     //        if (pos[1]+t[1]<params.position[1]+params.header_size[1]+10) translation[1] = 0;

        //     gui->translate(cid,translation);
        // }
    }

    void dragAction(NodeView * fw) override {
        auto prev_pos = getPosition(fw->getContextId());
        auto pos = ed::GetNodePosition(getId());

        translate(fw->getContextId(), Vec2d(pos.x,pos.y) - prev_pos);

        // ImGuiIO& io = ImGui::GetIO();
        // if (io.MouseReleased[ImGuiMouseButton_Left]) fw->do_group_or_ungroup(getId());
        // else fw->try_group_or_ungroup(getId());
    }

    void drawTreeMenu(NodeView * /*fw*/) override {
        auto root = getNode();
        if (!root) return;

        auto data_widget = root->internalData().get_or_create<sofaplugin::SofaDataWidget>();
        if (ImGui::TreeNodeEx(getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
            for (auto it=root->getSofaObject()->getDataFields().cbegin();it!=root->getSofaObject()->getDataFields().cend();it++) {
                data_widget->draw_sofa(*it);
            }

            for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) {
                visual::draw_tree_param(*it);
//                if (ImGui::TreeNodeEx((*it)->getName())) {
//                    ImGui::TreePop();
//                }
            }
            ImGui::TreePop();
        }
    }

    void showInsight(std::chrono::system_clock::time_point &/*beginHooverTime*/, void *&/*hoover*/) override  {

    }

    const char * getName() override{
        return m_node->getName();
    }

    void deleteNode() override {

    }

    core::BaseNode::SPtr duplicate(NodeView * ) override { return NULL; }

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode *>  & /*parentMap*/) override {}

    void draw(NodeView * fw) override {
        sofaplugin::SofaRoot * node = m_node;
        if (!node) return;
        ContextParam & node_param = m_params[fw->getContextId()];


        Vec4f c(1.0,0.3,0.0,0.9);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);


        ed::BeginNode(getId());
        ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

        auto posc = ImGui::GetCursorPos();
        m_header_size[0] = drawHeader(node_param.size[0]);
        drawRootPins(fw,node,node_param.size[0]-size_padding_x());

        if (! isExpanded()) {
            float sz = draw_connected_external_pins(fw,node_param.size[0]);
            m_header_size[0] = std::max((float) m_header_size[0],sz-16);
        }

        m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

        ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),0));
        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        if (isExpanded()) {
            float py = ImGui::GetCursorPosY();
            float child_sz = show_nodes_in_sofa(node,fw);
            draw_sofa_rectangle(fw,child_sz,ImGui::GetCursorPosY()-py);

            node_param.size[0] = std::max(m_header_size[0],(double) child_sz) + size_padding_x();
            node_param.size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();
        } else {
            // float sz = draw_connected_external_pins(fw,m_header_size[0]);

            node_param.size[0] = m_header_size[0] + size_padding_x();
            node_param.size[1] = m_header_size[1] + size_padding_y();
        }

        show_nodes_detached(node,fw);
    }

    void draw_sofa_rectangle(NodeView * fw,float sz_x,float sz_y) {
        ContextParam & node_param = m_params[fw->getContextId()];
        ImVec2 pos(node_param.position[0],node_param.position[1] + ed::GetNodeSize(getId()).y);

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
            if (node->getGroup()) continue;
            node->draw(fw);
        }
    }

    float show_nodes_in_sofa(sofaplugin::SofaRoot * node,NodeView * fw) {
        ContextParam & node_param = m_params[fw->getContextId()];

        double sz_x=0.0;
        float px = node_param.position[0] + 5;
        float py = node_param.position[1] + ed::GetNodeSize(getId()).y + 5;

        auto z_group = ed::GetNodeZPosition(getId());

        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());

            auto node_sz = object->draw_in_sofa(fw,px,py,node_param.size[0]-size_padding_x());
            ed::SetNodeZPosition(object->getId(),z_group+1);

            sz_x = std::max(sz_x,node_sz[0]);
            py+=node_sz[1]+2;
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());

            ed::SetNodeZPosition(node->getId(),z_group+1);
            auto node_sz = node->draw_in_sofa(fw,px,py,node_param.size[0]-size_padding_x());

            sz_x = std::max(sz_x,node_sz[0]);
            py+=node_sz[1]+2;
        }


        return sz_x;
    }

    void drawRootPins(NodeView * fw,sofaplugin::SofaRoot * sofa_root,double sz_x) {
        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = m_header_size[0];

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x, 0),
            ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

        ImGui::Spacing();

        ///INOUT
        if (fw->show_data_links()) {
            for (auto it=sofa_root->getInOutputLinks().cbegin();it!=sofa_root->getInOutputLinks().cend();it++) {
                core::BaseDataLinkInOut * link = *it;
                if (! is_hidden(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                float calc = data_link->draw(fw,sz_x);
                sz_inout = std::max(sz_inout,calc);
            }
        }

        double pos_y_inout = ImGui::GetCursorPosY();

        ///INPUT
        // if (fw->show_signals()) {
        //     for (auto it = sofa_root->getInputSignals().cbegin(); it != sofa_root->getInputSignals().cend(); it++) {
        //         core::BaseSignalIn * link = *it;
        //         if (! is_hidden(link)) continue;

        //         float sz = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link)->draw(fw, sz_x);
        //         sz_in = std::max(sz_in,sz);
        //     }
        // }
        if (fw->show_data_links()) {
            for (auto it = sofa_root->getDataListInputs().cbegin(); it != sofa_root->getDataListInputs().cend(); it++) {
                core::BaseDataListInput * link = *it;
                if (! is_hidden(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                float calc = data_link->draw(fw, sz_x);
                sz_in = std::max(sz_in, calc);
            }

            for (auto it=sofa_root->getInputLinks().cbegin();it!=sofa_root->getInputLinks().cend();it++) {
                core::BaseDataLinkIn * link = *it;
                if (! is_hidden(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                float calc = data_link->draw(fw,sz_x);
                sz_in = std::max(sz_in,calc);
            }
        }

        ///OUTPUT
        ImGui::SetCursorPosY(pos_y_inout);
//        if (fw->show_signals()) {
//            for (auto it=sofa_root->getOutputSignals().cbegin();it!=sofa_root->getOutputSignals().cend();it++) {
//                core::BaseSignalOut * link = *it;
//                if (! is_hidden(link)) continue;

//                float sz = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link)->draw(fw,sz_x);
//                sz_out = std::max(sz_out,sz);
//            }
//        }
        if (fw->show_data_links()) {
            for (auto it=sofa_root->getDataOuts().cbegin();it!=sofa_root->getDataOuts().cend();it++) {
                core::BaseDataOut * link = *it;
                if (! is_hidden(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                float calc = data_link->draw(fw,sz_x);
                sz_out = std::max(sz_out,calc);
            }

            for (auto it=sofa_root->getOutputLinks().cbegin();it!=sofa_root->getOutputLinks().cend();it++) {
                core::BaseDataLinkOut * link = *it;
                if (! is_hidden(link)) continue;

                auto data_link = NodeEditor::toPinGui(link);
                float calc = data_link->draw(fw,sz_x);
                sz_out = std::max(sz_out,calc);
            }
        }

        m_header_size[0] = std::max(sz_in+sz_out,sz_inout);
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
    //         if (node->p_detached.getValue()) continue;
    //         childs_width = std::max(childs_width,node->drawGroupedPins(fw,sz_x));
    //     }

    //     m_header_size[0] = std::max(m_header_size[0],(double)childs_width);
    // }

    float drawHeader(float size) override {
        sofaplugin::SofaRoot * node = m_node;
        if (!node) return 0.0;

        std::string taskType = std::string("SofaRoot");

        double name_size = ImGui::CalcTextSize(node->getName()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        const ImVec2 & p = ImGui::GetCursorPos();
        ImGui::PushID(&p_expanded);
        if (isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
        }
        ImGui::PopID();
        ImGui::SameLine();

        ImGui::SetCursorPosX(p.x + (size - name_size) * 0.5);
        ImGui::TextUnformatted(node->getName());

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::SetCursorPosX(p.x + (size - class_template_size) * 0.5);
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();

        return std::max(name_size,class_template_size);
    }

    SofaObjectRefGui::SPtr getGuiObject(sofa::core::objectmodel::BaseObject::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssist(obj);
        return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
    }

    SofaNodeRefGui::SPtr getGuiNode(sofa::simulation::Node::SPtr obj) const {
        auto sofa_assist = sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistNode>(obj);
        return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

    virtual void fillGrouped(size_t g, std::set<BaseNodeGui *> & res) override {
        sofaplugin::SofaRoot * node = m_node;
        if (!node) return;

        if (getGroup() == g)
            res.insert(this);

        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            node->fillGrouped(g,res);
        }
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) const override {
        sofa::simulation::Node * sofa_root = m_node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            auto object = getGuiObject(obj[i].get());
            object->gather_sockets(sockets);
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;
            auto node = getGuiNode(child[i].get());
            node->gather_sockets(sockets);
        }


        if (auto node = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
            for(auto* o : node->getDataListInputs()) {
                if(auto pin = NodeEditor::toPinGui<DataListInputPin>(o))
                    pin->gather_sockets(sockets);
            }
            for(auto* o : node->getDataOuts()) {
                if(auto pin = NodeEditor::toPinGui<DataOutPin>(o))
                    pin->gather_sockets(sockets);
            }
            for(auto* o : node->getInOutputLinks()) {
                if(auto pin = NodeEditor::toPinGui<DataLinkInOutPin>(o))
                    pin->gather_sockets(sockets);
            }
            for(auto* o : node->getInputLinks()) {
                if(auto pin = NodeEditor::toPinGui<DataLinkInPin>(o))
                    pin->gather_sockets(sockets);
            }

            for(auto* o : node->getOutputLinks()) {
                if(auto pin = NodeEditor::toPinGui<DataLinkOutPin>(o))
                    pin->gather_sockets(sockets);
            }
        }
    }

    bool is_internal_socket(BaseSocket* s, const std::vector<BaseSocket*> & sockets) {
        for (unsigned i=0;i<sockets.size();i++) {
            if (sockets[i] == s) return true;
        }
        return false;
    }

    float draw_connected_external_pins(NodeView * fw, double sz) {
        std::vector<BaseSocket*> sockets;
        gather_sockets(sockets);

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

            float name_size = ImGui::CalcTextSize((*it)->getPinName()).x;
            (*it)->draw(fw);
            ImGui::SameLine();
            ImGui::Text("%s",(*it)->getPinName());
            sz_in = std::max(sz_in,name_size+40);
        }

        ImGui::SetCursorPosY(py);
        for (auto it = external_sockets.cbegin();it!=external_sockets.cend();it++) {
            if (! (*it)->type()) continue;

            float name_size = ImGui::CalcTextSize((*it)->getPinName()).x;
            ImGui::SetCursorPosX(px + sz - name_size - 40);

            ImGui::Text("%s",(*it)->getPinName());
            ImGui::SameLine();
            (*it)->draw(fw);

            sz_out = std::max(sz_out,name_size+40);
        }

        return sz_in + sz_out;
    }

private:
    sofaplugin::SofaRoot * m_node;
    ed::NodeId m_ID;
    
    std::set<core::BaseConnectable*> m_export;

protected:


};


}

