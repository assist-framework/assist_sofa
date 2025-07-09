#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/VisualFactory.h>

namespace assist::visual {

class SofaObjectRefGui : public NodeActionGui, public core::InternalData {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaObjectRefGui> SPtr;
    typedef std::weak_ptr<SofaObjectRefGui> WPtr;

    SofaObjectRefGui(sofaplugin::BaseAssistSofaObject::SPtr node)
    : m_ID(this)
    , m_node(node)
    , m_external_pins()
    {
        if (core::TaskContainer * t = dynamic_cast<core::TaskContainer*>(m_node.get())) {
            hide_pin(&t->signal_connection);
            hide_pin(&t->signal_disconnection);
        }

        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            sofaplugin::SofaParamsWrapper::SPtr c = sofaplugin::toAssist(*it);


            auto & input = c->core::BaseConnectable::getInputs();
            auto & output = c->core::BaseConnectable::getOutputs();

            unsigned sz = 0;
            for (auto it=input.cbegin();it!=input.cend();it++) {
                if (dynamic_cast<sofaplugin::SofaParamsWrapper*>(*it)) continue;
                sz++;
            }
            for (auto it=output.cbegin();it!=output.cend();it++) {
                if (dynamic_cast<sofaplugin::SofaParamsWrapper*>(*it)) continue;
                sz++;
            }

            //if sz is !=0 we have at leas one connection with assist ==> we export the pin !
            if (sz != 0) m_show_sofa.insert(c.get());
        }

        m_has_pin = false;
    }

    virtual ~SofaObjectRefGui() { }

    void dragAction(NodeView * /*fw*/) override {}

    void resizeAction(NodeView * /*fw*/) override {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override {
    }


    void menuAction(NodeView * /*fw*/) override {
        static char s_filter[256];
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",m_node->getName());

            ImGui::InputText("Filter", s_filter, 256);
            auto filter = visual::to_lower(s_filter);

            ImGui::Separator();

            for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                if (!filter.empty()) {
                    auto match = to_lower((*it)->getName()).find(filter) != std::string::npos;
                    if (!match) continue;
                }
                auto c = sofaplugin::toAssist(*it).get();
                bool exported = m_show_sofa.contains(c);
                if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                    if (exported) m_show_sofa.insert(c);
                    else m_show_sofa.erase(c);
                }
            }

            ImGui::EndPopup();
        } else {
            memset(s_filter,0,256);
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
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) {
            mw->addPopupWidget([this]() {
                visual::TabViewFactory::draw(m_node.get());
            },m_node->getPathName());
        }
    }

    std::string getInternalDataName() { return std::string("SofaRef"); }

    ed::NodeId getId() const override { return m_ID; }

    float drawHeader(NodeView * /*fw*/,double sz_x) {
        std::string taskType = m_node->getClassName();

        double name_size = ImGui::CalcTextSize(m_node->getName()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::SetCursorPosX(posc[0] + sz_x * 0.5 - name_size * 0.5);
        ImGui::TextUnformatted(m_node->getName());

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::SetCursorPosX(posc[0] + sz_x * 0.5 - class_template_size * 0.5);
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();

        return std::max(name_size,class_template_size);
    }

    float drawPins(NodeView * fw,double sz_x) {
        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;

        if (m_has_pin) {
            ImGui::Spacing();
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sz_x-10, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
            m_has_pin = false;
        }

        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;
            if (! m_show_sofa.contains(wrapper.get())) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get_or_create<NodePinGui, SofaWrapperGui>(wrapper);
            data_link->draw(fw, sz_x);
            m_has_pin = true;
        }

        if (fw->show_data_links()) {
            for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
                core::BaseDataLinkInOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
                float calc = data_link->draw(fw,sz_x);
                sz_inout = std::max(sz_inout,calc);
                m_has_pin = true;
            }
        }

        double pos_y_inout = ImGui::GetCursorPosY();

        ///INPUT
        if (fw->show_signals()) {
            for (auto it = m_node->getInputSignals().cbegin(); it != m_node->getInputSignals().cend(); it++) {
                core::BaseSignalIn::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
                float calc = data_link->draw(fw, sz_x);
                sz_in = std::max(sz_in, calc);
                m_has_pin = true;
            }
        }

        if (fw->show_data_links()) {
            for (auto it = m_node->getDataListInputs().cbegin(); it != m_node->getDataListInputs().cend(); it++) {
                core::BaseDataListInput::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
                float calc = data_link->draw(fw, sz_x);
                sz_in = std::max(sz_in, calc);
                m_has_pin = true;
            }

            for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
                core::BaseDataLinkIn::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
                float calc = data_link->draw(fw,sz_x);
                sz_in = std::max(sz_in,calc);
                m_has_pin = true;
            }
        }


        ///OUTPUT
        ImGui::SetCursorPosY(pos_y_inout);
        if (fw->show_signals()) {
            for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
                core::BaseSignalOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
                float calc = data_link->draw(fw,sz_x);
                sz_out = std::max(sz_out,calc);
                m_has_pin = true;
            }
        }

        if (fw->show_data_links()) {
            for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
                core::BaseDataOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
                float calc = data_link->draw(fw,sz_x);
                sz_out = std::max(sz_out,calc);
                m_has_pin = true;
            }

            for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
                core::BaseDataLinkOut::SPtr link = *it;
                if (! is_hidden(link.get())) continue;

                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
                float calc = data_link->draw(fw,sz_x);
                sz_out = std::max(sz_out,calc);
                m_has_pin = true;
            }
        }

        return std::max(sz_inout,sz_in + sz_out + 10);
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

    float drawGroupedPins(NodeView * fw, double sz_x) {
        buildExternalPins();

        return m_external_pins.draw(fw,m_node->getSofa()->getPathName().c_str(),sz_x);
    }

    void buildExternalPins() {
        m_external_pins.clear_pins();
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;
            if (! m_show_sofa.contains(wrapper.get())) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get_or_create<NodePinGui,SofaWrapperGui>(wrapper);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it = m_node->getInputSignals().cbegin(); it != m_node->getInputSignals().cend(); it++) {
            core::BaseSignalIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it = m_node->getDataListInputs().cbegin(); it != m_node->getDataListInputs().cend(); it++) {
            core::BaseDataListInput::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            if (! data_link) continue;
            if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
            if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());
        }
    }

    void draw_links(NodeView * c) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get<NodePinGui>();
            if (data_link) data_link->draw_links(c);
        }

        for (auto it=m_node->getDataOuts().cbegin();it!=m_node->getDataOuts().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            data_link->draw_links(c);
        }

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            data_link->draw_links(c);
        }

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            data_link->draw_links(c);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            data_link->draw_links(c);
        }

        for (auto it=m_node->getDataListInputs().cbegin();it!=m_node->getDataListInputs().cend();it++) {
            core::BaseDataListInput::SPtr link = *it;
            DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
            data_link->draw_links(c);
        }

        for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
            core::BaseSignalIn::SPtr link = *it;
            SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
            data_link->draw_links(c);
        }

        for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            data_link->draw_links(c);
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

    //    Vec2d getSize() {
    //        auto sz = ed::GetNodeSize(getId());
    //        std::string taskType = m_node->getClassName();

    //        auto name_size = ImGui::CalcTextSize(m_node->getName());
    //        auto class_template_size = ImGui::CalcTextSize(taskType.c_str());

    //        float sz_x = std::max(name_size.x,class_template_size.x+15);
    //        sz_x = std::max(sz_x,sz_in + sz_out + 10);
    //        sz_x = std::max(sz_x,sz_inout);

    //        return Vec2d(sz_x,sz.y);
    //    }

    Vec2d draw_in_sofa(NodeView * fw, double x, double y, double sz_x) {
        Vec4f c = getColor(fw);

        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

        ed::BeginNode(m_ID);
        ed::SetNodePosition(getId(), ImVec2(x,y));
        ed::SetNodeZPosition(getId(),0);

        float header_sz = drawHeader(fw,sz_x);
        float pin_sz = drawPins(fw,sz_x-10);

        ImGui::Dummy(ImVec2(sz_x-10,0));

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        return Vec2d(std::max(header_sz,pin_sz),
                     ed::GetNodeSize(getId()).y);
    }

    void export_pin(core::BaseConnectable* c) { m_hidden_assist.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_hidden_assist.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_hidden_assist.find(c) == m_hidden_assist.cend(); }

    sofaplugin::BaseAssistSofaObject::SPtr getNode() { return m_node; }

    const GroupNodePinGui & getExternalPins() { return m_external_pins; }

private:
    ed::NodeId m_ID;
    sofaplugin::BaseAssistSofaObject::SPtr m_node;
    std::set<core::BaseConnectable*> m_hidden_assist;
    std::set<sofaplugin::SofaParamsWrapper*> m_show_sofa;
    bool m_has_pin;

    GroupNodePinGui m_external_pins;
};


}

