#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofa/widget/SofaDataWidget.h>

namespace assist::visual {

class SofaObjectRefGui : public NodeActionGui, public core::InternalData {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaObjectRefGui> SPtr;
    typedef std::weak_ptr<SofaObjectRefGui> WPtr;

    SofaObjectRefGui(sofaplugin::BaseAssistSofaObject::SPtr node)
    : m_ID(this)
    , m_node(node)
    {
        if (core::TaskContainer * t = dynamic_cast<core::TaskContainer*>(m_node.get())) {
            hide_pin(&t->signal_connection);
            hide_pin(&t->signal_disconnection);
        }


        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            sofaplugin::SofaParamsWrapper::SPtr c = sofaplugin::toAssist(*it);

            std::vector<core::BaseConnectable*> connected;
            c->getInputs(connected);
            c->getOutputs(connected);

            unsigned sz = 0;
            for (unsigned i=0;i<connected.size();i++) {
                if (dynamic_cast<sofaplugin::SofaParamsWrapper*>(connected[i])) continue;
                sz++;
            }

            //if sz is !=0 we have at leas one connection with assist ==> we export the pin !
            if (sz != 0) m_show_sofa.insert(c.get());
        }
    }

    virtual ~SofaObjectRefGui() { }

    void dragAction(NodeView * /*fw*/) override {}

    void resizeAction(NodeView * /*fw*/) override {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    void menuAction(NodeView * /*fw*/) override {
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",m_node->getName());
            ImGui::Separator();

            for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                auto c = sofaplugin::toAssist(*it).get();
                bool exported = m_show_sofa.contains(c);
                if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                    if (exported) m_show_sofa.insert(c);
                    else m_show_sofa.erase(c);
                }
            }

            ImGui::EndPopup();
        }
    }

    void drawTreeMenu(NodeView * /*fw*/) override {
        if (ImGui::TreeNodeEx(m_node->getName(),ImGuiTreeNodeFlags_DefaultOpen)) {

            auto data_widget = m_node->internalData().get_or_create<sofaplugin::SofaDataWidget>();
            for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                data_widget->draw_sofa(*it);
            }

            ImGui::Separator();
            ImGui::PushID(ImGuiID((long) m_node.get()+1));
//            if (ImGui::TreeNode("Sofa Links")) {
            if (ImGui::TreeNodeEx("Sofa Links",ImGuiTreeNodeFlags_DefaultOpen)) {
                for (auto it=m_node->getLinks().cbegin();it!=m_node->getLinks().cend();it++) {
                    ImGui::Text("%s: %s",(*it)->getName().c_str(),(*it)->getValueString().c_str());
                }
                ImGui::TreePop(); // for the hidden tree push above
            }
            ImGui::PopID();

            if (m_node->getParams().size()) {
                ImGui::Separator();
            }

            ImGui::TreePop();
        }
    }

    void doubleClickAction(NodeView * /*fw*/) override {
        visual::BaseWidget::SPtr sofaw(new sofaplugin::SofaObjectTab(m_node.get()));
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) mw->addPopupWidget(sofaw,m_node->getPathName());
    }

    std::string getInternalDataName() { return std::string("SofaRef"); }

    ed::NodeId getId() const override { return m_ID; }

    Vec2d getSize() {
        auto sz = ed::GetNodeSize(getId());
        std::string taskType = m_node->getClassName();

        auto name_size = ImGui::CalcTextSize(m_node->getName());
        auto class_template_size = ImGui::CalcTextSize(taskType.c_str());

        // double sz_y = name_size.y+class_template_size.y+25;
        // for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
        //     if (m_owner->is_exported(*it)) sz_y += name_size.y+5;
        // }


         return Vec2d(std::max(name_size.x,class_template_size.x+15),sz.y);
    }

    void drawHeader(NodeView * /*fw*/,double sz_x) {
        std::string taskType = m_node->getClassName();

        double name_size = ImGui::CalcTextSize(m_node->getName()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - name_size * 0.5,
                                   posc[1]));

        ImGui::TextUnformatted(m_node->getName());

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - class_template_size * 0.5,
                                   posc[1] + 15));

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();

        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x-10, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    void drawPins(NodeView * fw,double sz_x) {
        double left_pos = sz_x - 10;

        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;
            if (! m_show_sofa.contains(wrapper.get())) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get_or_create<NodePinGui, SofaWrapperGui>(wrapper);
            data_link->draw(fw, left_pos);
        }

        ImVec2 posc = ImGui::GetCursorPos();
        Vec2d cursor_position = Vec2d(posc.x,posc.y);

        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;


        double pos_y = ImGui::GetCursorPosY();
        if (fw->show_signals()) {
            bool has_signal = false;

            for (auto it = m_node->getInputSignals().cbegin(); it != m_node->getInputSignals().cend(); it++) {
                core::BaseSignalIn::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
                float calc = data_link->draw(fw, left_pos);
                sz_in = std::max(sz_in, calc);
                has_signal = true;
            }

            double pos_y_signal = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],pos_y));

            for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
                core::BaseSignalOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_out = std::max(sz_out,calc);
                has_signal = true;
            }

            double y_signal_out = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],std::max(pos_y_signal,y_signal_out)));
            if (has_signal) {
                ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(sz_x, 0),
                    ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

                ImGui::Spacing();
            }
        }

        if (fw->show_data_links()) {
            for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
                core::BaseDataLinkInOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_inout = std::max(sz_inout,calc);
            }

            double pos_y_inout = ImGui::GetCursorPosY();

            for (auto it = m_node->getDataListInputs().cbegin(); it != m_node->getDataListInputs().cend(); it++) {
                core::BaseDataListInput::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
                float calc = data_link->draw(fw, left_pos);
                sz_in = std::max(sz_in, calc);
            }

            for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
                core::BaseDataLinkIn::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_in = std::max(sz_in,calc);
            }

            double height_in = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],pos_y_inout));

            for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
                core::BaseDataOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_out = std::max(sz_out,calc);
            }

            for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
                core::BaseDataLinkOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
                float calc = data_link->draw(fw,left_pos);
                sz_out = std::max(sz_out,calc);
            }

            double height_out = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(cursor_position[0],std::max(height_in,height_out)));
        }
    }

    void update_links() {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get<NodePinGui>();
            if (data_link) data_link->update_links();
        }

        for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            data_link->update_links();
        }

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            data_link->update_links();
        }

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            data_link->update_links();
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            data_link->update_links();
        }

        for (auto it=m_node->getDataListInputs().cbegin();it!=m_node->getDataListInputs().cend();it++) {
            core::BaseDataListInput::SPtr link = *it;
            DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
            data_link->update_links();
        }

        for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
            core::BaseSignalIn::SPtr link = *it;
            SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
            data_link->update_links();
        }

        for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            data_link->update_links();
        }
    }

    void getPins(NodeView * fw,std::vector<GuiPinData *> & in,std::vector<GuiPinData *> & out) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;
            if (! m_show_sofa.contains(wrapper.get())) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get_or_create<NodePinGui,SofaWrapperGui>(wrapper);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it = m_node->getInputSignals().cbegin(); it != m_node->getInputSignals().cend(); it++) {
            core::BaseSignalIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it = m_node->getDataListInputs().cbegin(); it != m_node->getDataListInputs().cend(); it++) {
            core::BaseDataListInput::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            if (data_link) {
                if (fw->isConnected(data_link->getPinDataIn())) in.push_back(data_link->getPinDataIn());
                if (fw->isConnected(data_link->getPinDataOut())) out.push_back(data_link->getPinDataOut());
            }
        }
    }

    void getLinks(std::vector<LinkGui*> & c) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get<NodePinGui>();
            if (data_link) data_link->getLinks(c);
        }

        for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=m_node->getDataListInputs().cbegin();it!=m_node->getDataListInputs().cend();it++) {
            core::BaseDataListInput::SPtr link = *it;
            DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
            core::BaseSignalIn::SPtr link = *it;
            SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
            data_link->getLinks(c);
        }

        for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            data_link->getLinks(c);
        }
    }

    Vec4f getColor(NodeView * fw) {
//        if (getId() == fw->getGroupingGroup()) return Vec4f(0,255,0,255);

        // if (!getTag().empty()) {
        //     auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        //     auto it = node_editor->getTagColors().find(getTag());
        //     if (it!=node_editor->getTagColors().cend()) return it->second;
        // }

        return fw->get_task_color();
    }

    void draw(NodeView * fw, double x, double y,double sz_x) {
        // ContextParam & node_param = m_params[fw->getContextId()];

        //    auto alpha = fw->p_alpha.getValue();
        Vec4f c = getColor(fw);

        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

        ed::BeginNode(m_ID);

        ed::SetNodePosition(getId(), ImVec2(x,y));
        // ImVec2 posc = ImGui::GetCursorPos();
        // node_param.cursor_position = Vec2d(posc.x,posc.y);
        ImGui::Dummy(ImVec2(sz_x-10,0));

        drawHeader(fw,sz_x);
        drawPins(fw,sz_x);

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();
    }

    void export_pin(core::BaseConnectable* c) { m_hidden_assist.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_hidden_assist.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_hidden_assist.find(c) == m_hidden_assist.cend(); }

    sofaplugin::BaseAssistSofaObject::SPtr getNode() { return m_node; }

private:
    ed::NodeId m_ID;
    sofaplugin::BaseAssistSofaObject::SPtr m_node;
    std::set<core::BaseConnectable*> m_hidden_assist;
    std::set<sofaplugin::SofaParamsWrapper*> m_show_sofa;
};


}

