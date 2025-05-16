#pragma once

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::visual {

class SofaRootNodeGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaRootNodeGui> SPtr;
    typedef std::weak_ptr<SofaRootNodeGui> WPtr;

    Params<bool> p_expanded;

    sofaplugin::SofaRoot::WPtr getNode() { return m_node; }

    bool isExpanded() const { return p_expanded.getValue(); }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    inline ed::NodeId getId() const { return m_ID; }

    void renderWidget(int ,NodeView * ) override {}

    void menuAction(NodeView * /*fw*/) {
        auto node = m_node.lock();
        if (!node) return;

        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",node->getName().c_str());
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

    void update_links() {
        sofaplugin::SofaRoot::SPtr node = m_node.lock();
        if (!node) return;

        sofa::simulation::Node * sofa_root = node->getSofaObject();

        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i]==NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;

            auto object = getGuiObject(obj[i].get());
            object->update_links();
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            node->update_links();
        }

        for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            data_link->update_links();
        }

        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            data_link->update_links();
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            data_link->update_links();
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            data_link->update_links();
        }

        for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
            core::BaseDataListInput::SPtr link = *it;
            DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
            data_link->update_links();
        }

        for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
            core::BaseSignalIn::SPtr link = *it;
            SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
            data_link->update_links();
        }

        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            data_link->update_links();
        }
    }

    void doubleClickAction(NodeView * /*fw*/) {
       if (isExpanded()) group();
       else expand();
    }

    void resizeAction(NodeView * /*fw*/) {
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

    void translate(const std::string & cid,const Vec2d & t) {
        auto node = m_node.lock();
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

    void dragAction(NodeView * fw) {
        auto prev_pos = getPosition(fw->getContextId());
        auto pos = ed::GetNodePosition(getId());

        translate(fw->getContextId(), Vec2d(pos.x,pos.y) - prev_pos);

        ImGuiIO& io = ImGui::GetIO();
        if (io.MouseReleased[ImGuiMouseButton_Left]) fw->do_group_or_ungroup(getId());
        else fw->try_group_or_ungroup(getId());
    }

    void drawTreeMenu(NodeView * /*fw*/) {
        auto root = getNode().lock();
        if (!root) return;

        auto data_widget = root->internalData().get_or_create<sofaplugin::SofaDataWidget>();
        if (ImGui::TreeNodeEx(getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
            for (auto it=root->getSofaObject()->getDataFields().cbegin();it!=root->getSofaObject()->getDataFields().cend();it++) {
                data_widget->draw_sofa(*it);
            }

            for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) {
                if (ImGui::TreeNodeEx((*it)->getName().c_str())) {
                    draw_widget(*it);
                    ImGui::TreePop();
                }
            }
            ImGui::TreePop();
        }
    }

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) {

    }

    const std::string &getName() {
        return m_node.lock()->getName();
    }

    void deleteNode() {

    }

    core::BaseNode::SPtr duplicate(NodeView * ) {}

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr>  & parentMap) {}

    void draw(NodeView * fw) {
        sofaplugin::SofaRoot::SPtr node = m_node.lock();
        if (!node) return;

        Vec4f c(1.0,0.3,0.0,1.0);// = fw->getColor(getId());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

        ContextParam & node_param = m_params[fw->getContextId()];

        ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

        ed::BeginNode(getId());
        ImVec2 posc = ImGui::GetCursorPos();
        m_cursor_position = Vec2d(posc.x,posc.y);

        auto child_size = getChildSize(node,fw);

        if (isExpanded())
            ImGui::Dummy(ImVec2(m_header_size[0],m_header_size[1]-25));

        drawHeader(node,fw);
        drawRootPins(fw,child_size[0]);

        if (! isExpanded())
            drawExternalPins(fw,child_size[0]);



//        drawRootPins(fw, size.x-20);
//        if (! isExpanded()) return;


        m_minimum_size = Vec2d(m_header_size[0],m_header_size[1]);
//        if (node_param.size[0]<m_minimum_size[0]) node_param.size[0] = m_minimum_size[0];
//        if (node_param.size[1]<m_minimum_size[1]) node_param.size[1] = m_minimum_size[1];

        //    if (isExpanded())

        ed::EndNode();
        ImGui::PopStyleVar();
        ed::PopStyleColor();

        if (isExpanded()) {
            draw_resize(fw,child_size);

            show_nodes(node,fw,child_size);
            // if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
            //     fit_size_to_childs(fw);
        }
    }

    void draw_resize(NodeView * fw, Vec2d child_size) {
//        Vec2d size = getSize(fw->getContextId());

//        ContextParam & node_param = m_params[fw->getContextId()];

        auto pos = getPosition(fw->getContextId());
        ImVec2 posHeader(pos[0],pos[1] + m_header_size[1] - 5);
        double w = (float) child_size[0] + 15;
        double h = (float) child_size[1] - m_header_size[1] + 10;
        ImVec2 size_resize(w ,h );

        auto drawList  = ImGui::GetWindowDrawList();

        auto& editorStyle = ed::GetStyle();
        drawList->AddRectFilled(posHeader,posHeader + size_resize,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
        drawList->AddRect(posHeader,posHeader + size_resize,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
    }

    Vec2d getChildSize(sofaplugin::SofaRoot::SPtr node,NodeView * /*fw*/) {
//        ContextParam & node_param = m_params[fw->getContextId()];
        sofa::simulation::Node * sofa_root = node->getSofaObject();

        double sz_x = 0;
        double sz_y = m_header_size[1];

        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;

            auto object = getGuiObject(obj[i].get());
            auto sz = object->getSize();
            sz_x = std::max(sz[0]+10,sz_x);
            sz_y += sz[1];
        }
        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            auto sz = node->getSize();
            sz_x = std::max(sz[0]+10,sz_x);
            sz_y += sz[1];
        }

        m_header_size[0] = sz_x;

        return Vec2d(sz_x,sz_y);
    }

    void show_nodes(sofaplugin::SofaRoot::SPtr node,NodeView * fw, Vec2d child_size) {
//        ContextParam & node_param = m_params[fw->getContextId()];
        double y = m_header_size[1];
        auto pos = getPosition(fw->getContextId());

        sofa::simulation::Node * sofa_root = node->getSofaObject();
        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            auto sz = object->getSize();
            object->draw(fw,pos[0]+5,pos[1]+y,child_size[0]);
            y += sz[1];
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            auto sz = node->getSize();
            node->draw(fw,pos[0]+5,pos[1]+y,child_size[0]);
            y += sz[1];
        }
    }

    // void get_internal_nodes(size_t  nodeid, std::set<core::BaseNode::SPtr> & nodes) {
    //     std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(nodeid);

    //     for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
    //         nodes.insert((*it));

    //         if (std::dynamic_pointer_cast<core::GroupNode>(*it)) {
    //             get_internal_nodes((*it)->getId(), nodes);
    //         }
    //     }
    // }


    void drawRootPins(NodeView * fw,double sz_x) {
        sofaplugin::SofaRoot::SPtr sofa_root = m_node.lock();
        if (!sofa_root) return;

        double left_pos = sz_x - 10;

        ImVec2 posc = ImGui::GetCursorPos();
        Vec2d cursor_position = Vec2d(posc.x,posc.y);

        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x, 0),
            ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

        ImGui::Spacing();

        double pos_y = ImGui::GetCursorPosY();
        if (fw->show_signals()) {
            bool has_signal = false;

            for (auto it = sofa_root->getInputSignals().cbegin(); it != sofa_root->getInputSignals().cend(); it++) {
                core::BaseSignalIn::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
                float calc = data_link->draw(fw, left_pos);
                sz_in = std::max(sz_in, calc);
                has_signal = true;
            }

            double pos_y_signal = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],pos_y));

            for (auto it=sofa_root->getOutputSignals().cbegin();it!=sofa_root->getOutputSignals().cend();it++) {
                core::BaseSignalOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_out = std::max(sz_out,calc);
                has_signal = true;
            }

            double y_signal_out = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],std::max(pos_y_signal,y_signal_out)));

        }

        if (fw->show_data_links()) {
            for (auto it=sofa_root->getInOutputLinks().cbegin();it!=sofa_root->getInOutputLinks().cend();it++) {
                core::BaseDataLinkInOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_inout = std::max(sz_inout,calc);
            }

            double pos_y_inout = ImGui::GetCursorPosY();

            for (auto it = sofa_root->getDataListInput().cbegin(); it != sofa_root->getDataListInput().cend(); it++) {
                core::BaseDataListInput::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
                float calc = data_link->draw(fw, left_pos);
                sz_in = std::max(sz_in, calc);
            }

            for (auto it=sofa_root->getInputLinks().cbegin();it!=sofa_root->getInputLinks().cend();it++) {
                core::BaseDataLinkIn::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_in = std::max(sz_in,calc);
            }

            double height_in = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],pos_y_inout));

            for (auto it=sofa_root->getDataOut().cbegin();it!=sofa_root->getDataOut().cend();it++) {
                core::BaseDataOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_out = std::max(sz_out,calc);
            }

            for (auto it=sofa_root->getOutputLinks().cbegin();it!=sofa_root->getOutputLinks().cend();it++) {
                core::BaseDataLinkOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_out = std::max(sz_out,calc);
            }

            double height_out = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],std::max(height_in,height_out)));
        }

        m_header_size[1] += ImGui::GetCursorPos().y - posc.y;
    }

    void drawExternalPins(NodeView * fw,double sz_x) {
//        auto size = ed::GetNodeSize(getId());

        //            if (has_signal) {
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x, 0),
            ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

        ImGui::Spacing();
        //            }

        std::vector<GuiPinData *> in;
        std::vector<GuiPinData *> out;
        getPins(fw,in,out);

        auto p = ImGui::GetCursorPos();
        for (unsigned i=0;i<in.size();i++) {
            in[i]->draw(fw,0);
            ImGui::SameLine();
            ImGui::Text("%s",in[i]->getOwner()->getName().c_str());
        }

        ImGui::SetCursorPosY(p.y);
        for (unsigned i=0;i<out.size();i++) {
            ImGui::SetCursorPosX(p.x+sz_x-30);
//            ImGui::SameLine();
//            ImGui::Text("%s",in[i]->getOwner()->getName().c_str());
            out[i]->draw(fw,0);
        }
    }

    void getPins(NodeView * fw,std::vector<GuiPinData *> & in,std::vector<GuiPinData *> & out) {
        sofaplugin::SofaRoot::SPtr sofa_root = m_node.lock();
        if (!sofa_root) return;

        auto &obj = sofa_root->getSofaObject()->object;
        auto &child = sofa_root->getSofaObject()->child;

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
        sofaplugin::SofaRoot::SPtr node = m_node.lock();
        if (!node) return;

        sofa::simulation::Node * sofa_root = node->getSofaObject();

        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i]==NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;

            auto object = getGuiObject(obj[i].get());
            object->getLinks(c);
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            node->getLinks(c);
        }

        for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
            core::BaseDataListInput::SPtr link = *it;
            DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
            core::BaseSignalIn::SPtr link = *it;
            SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            data_link->getLinks(c);
        }
    }

    void drawHeader(sofaplugin::SofaRoot::SPtr node,NodeView * /*fw*/) {
        std::string taskType = std::string("SofaRoot");

        double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


        ImGui::SetCursorPos(ImVec2(m_cursor_position[0],
                                   m_cursor_position[1]));

        //    ImGui::PushItemWidth(ImGui::CalcTextSize(node->getName().c_str()).x);
        //    if (ImGui::TreeNodeEx(node->getName().c_str())) {
        //        expand();
        //        ImGui::TreePop();
        //    } else {
        //        group();
        //    }
        //    ImGui::PopItemWidth();

        ImGui::PushID(&p_expanded);
        if (isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
        }
        ImGui::PopID();

        ImGui::SameLine();

        ImGui::TextUnformatted(node->getName().c_str());

        ImGui::SetCursorPos(ImVec2(m_cursor_position[0],
                                   m_cursor_position[1]+15));
        ImGui::TextUnformatted(taskType.c_str());

        float sx = std::max(name_size,class_template_size);

        if (!isExpanded()) {
            ImGui::Spacing();
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sx, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
        }

        // float pos_y_inout = ImGui::GetCursorPosY();

        float sz_in = 0.0;
        // for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        //     core::BaseParameter::SPtr param = *it;

        //     ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
        //     float calc = data_link->draw(fw, node_param.size[0]);
        //     sz_in = std::max(sz_in, calc);
        // }

        float s_in = ImGui::GetCursorPos().y;
        // ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

        float sz_out = 0.0;
        // for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        //     core::BaseParameter::SPtr param = *it;

        //     ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
        //     float calc = data_link->draw(fw, getSize(fw->getContextId())[0]);
        //     sz_out = std::max(sz_out, calc);
        // }

        float s_out = ImGui::GetCursorPos().y;
        float size_pins = std::max(s_in,s_out);

        m_header_size = Vec2d(std::max(sx,sz_in + sz_out + 20),
                              size_pins - m_cursor_position[1]+20);
    }

    SofaObjectRefGui::SPtr getGuiObject(sofa::core::objectmodel::BaseObject::SPtr obj) {
        auto sofa_assist = sofaplugin::BaseAssistSofaObject::toAssist(obj);
        return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
    }

    SofaNodeRefGui::SPtr getGuiNode(sofa::simulation::Node::SPtr obj) {
        auto sofa_assist = sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistNode>(obj);
        return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);

//        auto sofa_assist = sofaplugin::BaseAssistSofaObject::toAssist(obj);
//        return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist.get());
    }

private:
    sofaplugin::SofaRoot::WPtr m_node;
    ed::NodeId m_ID;
    // std::map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<SofaObjectRefGui> > m_sofa_object;
    // std::map<sofa::simulation::Node *,std::shared_ptr<SofaNodeRefGui> > m_sofa_nodes;

protected:

    SofaRootNodeGui(sofaplugin::SofaRoot::WPtr node)
        : p_expanded(initParams(&p_expanded,false,"expanded",""))
        , m_node(node)
        , m_ID(this)
    //    , m_resize(this)
    {}

};


}

