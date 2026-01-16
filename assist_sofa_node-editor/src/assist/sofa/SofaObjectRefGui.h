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
public:

    typedef std::shared_ptr<SofaObjectRefGui> SPtr;
    typedef std::weak_ptr<SofaObjectRefGui> WPtr;

    SofaObjectRefGui(sofaplugin::BaseAssistSofaWrapper * node)
    : m_ID(this)
    , m_node(node)
    {
        m_has_pin = false;
    }
    virtual ~SofaObjectRefGui() { }

    void dragAction(NodeView * /*fw*/) override {}

    void resizeAction(NodeView * /*fw*/) override {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    // void showInsight(std::chrono::system_clock::time_point &/*beginHooverTime*/, void *&/*hoover*/) override {}

    void showTaskNodeInsights(sofaplugin::BaseAssistInSofaObject* task) {
        std::stringstream msg;
        msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << std::endl;
        // msg << task->getDescription() << std::endl;

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(122, 86, 153), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
    }

    void showLocalTaskInsights(core::BaseLocalTask* task) {
        std::stringstream msg;
        msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << " n_exec=" << task->getNbExec() <<  std::endl;
        msg << task->getHelp() << std::endl;

        if (auto c = dynamic_cast<core::SignalContainer*>(task)) {
            fill_signal_message(msg,c);
        }

        msg << "Requirements:" << std::endl;
        const auto & req = task->getPolicy()->get_requirements();
        for (unsigned i=0;i<req.size();i++) {
            msg << " -" << core::helper::NameDecoder::decodeFullClassName(req[i]->typeInfo()) << ": " << req[i]->toString() << std::endl;
        }

        msg << "Inputs:" << std::endl;
        const auto & inputs = task->getPolicy()->get_inputs();
        for (unsigned i=0;i<inputs.size();i++) {
            msg << " -" << core::helper::NameDecoder::decodeFullClassName(inputs[i]->typeInfo()) << ": " <<inputs[i]->toString() << std::endl;
        }

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(122, 86, 153), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
    }

    void showInsight(std::chrono::system_clock::time_point & beginHooverTime,void * & hoover) {
        if (auto node = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(m_node)) {
            for(unsigned t=0;t<node->getTasks().size();t++) {
                core::BaseLocalTask* task = node->getTasks()[t];

                auto task_link = NodeEditor::toPinGui<DataTaskPinGui>(task);
                if(!task_link) continue;

                if (task_link->isHoovered()) {
                    if (task != hoover) {
                        beginHooverTime = std::chrono::system_clock::now();
                        hoover = task;
                        return;
                    }

                    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME) {
                        showLocalTaskInsights(task);
                    }

                    return;
                }
            }

            if (node != hoover) {
                beginHooverTime = std::chrono::system_clock::now();
                hoover = node;
                return;
            }

            if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
            {
                showTaskNodeInsights(node);
            }
        }
    }

    void menuAction(NodeView * /*fw*/) override {
        static char s_filter[256];
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",m_node->getName());

            ImGui::InputText("Filter", s_filter, 256);
            auto filter = visual::to_lower(s_filter);

            ImGui::Separator();

            if(ImGui::TreeNode("Pins")) {
                for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                    if (!filter.empty()) {
                        auto match = visual::to_lower((*it)->getName()).find(filter) != std::string::npos;
                        if (!match) continue;
                    }
                    auto c = sofaplugin::toAssist(*it);
                    
                    auto pin = NodeEditor::toPinGui(c);

                    if(pin->is_forced_visible)
                        ImGui::BeginDisabled();

                    ImGui::PushID(c);
                    ImGui::Checkbox(c->getName(), (bool*)&pin->visibility);
                    ImGui::PopID();

                    if(pin->is_forced_visible)
                        ImGui::EndDisabled();
                    
                    // bool exported = m_show_sofa.contains(c);
                    // if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                    //     if (exported) m_show_sofa.insert(c);
                    //     else m_show_sofa.erase(c);
                    // }
                }
                ImGui::TreePop();
            }

            ImGui::EndPopup();
        } else {
            memset(s_filter,0,256);
        }
    }

    void drawTreeMenu(NodeView * /*fw*/) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    void doubleClickAction(NodeView * /*fw*/) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) {
            mw->addPopupWidget([this]() {
                visual::TabViewFactory::invoke(m_node);
                return true;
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

        ImGui::SetCursorPosX(posc[0] + (sz_x - name_size - 10) * 0.5);
        ImGui::TextUnformatted(m_node->getName());

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(ImColor(255, 255, 255, 80)));
        ImGui::SetCursorPosX(posc[0] + (sz_x - class_template_size - 10) * 0.5);
        ImGui::TextUnformatted(taskType.c_str());
        ImGui::PopStyleColor();

        return std::max(name_size,class_template_size)+20;
    }

    float drawPins(NodeView * fw,double sz_x) {
        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;
        float sz_task = 0;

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
            // if (! m_show_sofa.contains(wrapper)) continue;

            auto data_link = NodeEditor::toPinGui(wrapper);
            data_link->draw(fw, sz_x);
            m_has_pin = true;
        }

        if (auto node = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(m_node)) {
            if (fw->show_data_links()) {
                for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
                    core::BaseDataLinkInOut * link = *it;
                    if (! is_hidden(link)) continue;

                    auto data_link = NodeEditor::toPinGui(link);
                    float calc = data_link->draw(fw,sz_x);
                    sz_inout = std::max(sz_inout,calc);
                    m_has_pin = true;
                }
            }

            double pos_y_inout = ImGui::GetCursorPosY();

            // ///INPUT
            // if (fw->show_signals()) {
            //     for (auto it = m_node->getInputSignals().cbegin(); it != m_node->getInputSignals().cend(); it++) {
            //         core::BaseSignalIn * link = *it;
            //         if (! is_hidden(link)) continue;

            //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
            //         float calc = data_link->draw(fw, sz_x);
            //         sz_in = std::max(sz_in, calc);
            //         m_has_pin = true;
            //     }
            // }

            if (fw->show_data_links()) {
                for (auto it = node->getDataListInputs().cbegin(); it != node->getDataListInputs().cend(); it++) {
                    core::BaseDataListInput * link = *it;
                    if (! is_hidden(link)) continue;

                    auto data_link = NodeEditor::toPinGui(link);
                    float calc = data_link->draw(fw, sz_x);
                    sz_in = std::max(sz_in, calc);
                    m_has_pin = true;
                }

                for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
                    core::BaseDataLinkIn * link = *it;
                    if (! is_hidden(link)) continue;

                    auto data_link = NodeEditor::toPinGui(link);
                    float calc = data_link->draw(fw,sz_x);
                    sz_in = std::max(sz_in,calc);
                    m_has_pin = true;
                }
            }
            float pos_y_in = ImGui::GetCursorPosY();

            ///OUTPUT
            ImGui::SetCursorPosY(pos_y_inout);
    //        if (fw->show_signals()) {
    //            for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
    //                core::BaseSignalOut * link = *it;
    //                if (! is_hidden(link)) continue;

    //                NodePinGui::SPtr data_link = NodeEditor::toGui(link);
    //                float calc = data_link->draw(fw,sz_x);
    //                sz_out = std::max(sz_out,calc);
    //                m_has_pin = true;
    //            }
    //        }

            if (fw->show_data_links()) {
                for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
                    core::BaseDataOut * link = *it;
                    if (! is_hidden(link)) continue;

                    auto data_link = NodeEditor::toPinGui(link);
                    float calc = data_link->draw(fw,sz_x);
                    sz_out = std::max(sz_out,calc);
                    m_has_pin = true;
                }

                for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
                    core::BaseDataLinkOut * link = *it;
                    if (! is_hidden(link)) continue;

                    auto data_link = NodeEditor::toPinGui(link);
                    float calc = data_link->draw(fw,sz_x);
                    sz_out = std::max(sz_out,calc);
                    m_has_pin = true;
                }
            }
            float pos_y_out = ImGui::GetCursorPosY();

            ImGui::SetCursorPosY(std::max(pos_y_in, pos_y_out));
            ImGui::Dummy(ImVec2(0,0));

            for(core::BaseLocalTask* task : node->getTasks()) {
                auto task_link = NodeEditor::toPinGui(task);
                if(!task_link) continue;

                sz_task = std::max(sz_task, task_link->draw(fw, sz_x));
            }
        }

        return std::max(std::max(sz_task, sz_inout),sz_in + sz_out + 10);
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) const {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            if ((*it) == NULL) continue;
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;

            auto data_link = NodeEditor::toPinGui(wrapper);
            data_link->gather_sockets(sockets);
        }

        if (auto node = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(m_node)) {
            // if(auto pin = NodeEditor::toPinGui<core::DataTaskPinGui>(node))
            //     pin->gather_sockets(sockets);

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
            for(auto* tasks : node->getTasks()) {
                if(auto pin = NodeEditor::toPinGui(tasks))
                    pin->gather_sockets(sockets);

                for(auto* o :tasks->getOutputSignals()) {
                    if(auto pin = NodeEditor::toPinGui<SignalOutPin>(o))
                        pin->gather_sockets(sockets);
                }
            }
        }
    }

    void get_links(std::vector<LinkGui*> & links) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssist(*it);
            if( wrapper==NULL) continue;

            auto data_link = NodeEditor::toPinGui(wrapper);
            if (data_link) data_link->get_links(links);
        }

        if (auto node = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(m_node)) {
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

            for(core::BaseLocalTask* task : node->getTasks()) {
                auto task_link = NodeEditor::toPinGui(task);
                if(!task_link) continue;

                task_link->get_links(links);
            }

            // for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
            //     core::BaseSignalIn * link = *it;
            //     SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
            //     data_link->get_links(c);
            // }

    //        for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
    //            core::BaseSignalOut * link = *it;
    //            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
    //            data_link->get_links(links);
    //        }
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

    sofaplugin::BaseAssistSofaWrapper * getNode() { return m_node; }

private:
    ed::NodeId m_ID;
    sofaplugin::BaseAssistSofaWrapper * m_node;
    std::set<core::BaseConnectable*> m_hidden_assist;
    // std::set<sofaplugin::SofaParamsWrapper*> m_show_sofa;
    bool m_has_pin;
};


}

