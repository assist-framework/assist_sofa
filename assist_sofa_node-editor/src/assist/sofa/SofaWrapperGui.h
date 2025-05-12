#pragma once

#include <assist/visual/drawing/PinGui.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::visual {

// class BaseSofaObjectRefGui : public NodeActionGui, public core::InternalData {
// public:
//     typedef std::shared_ptr<BaseSofaObjectRefGui> SPtr;
//     typedef std::weak_ptr<BaseSofaObjectRefGui> WPtr;

//     virtual Vec2d getSize() = 0 ;

//     virtual void draw(NodeView * fw, double x, double y,double sz_x) = 0;

//     virtual void getLinks(std::vector<LinkGui*> & c) = 0;

//     virtual void update_links() = 0;

//     virtual void getPins(NodeView * fw,std::vector<NodePinGui*> & c) = 0;

// };


// class SofaWarpObjectGui : public BaseSofaObjectRefGui{
// public:

//     typedef std::shared_ptr<SofaWarpObjectGui> SPtr;
//     typedef std::weak_ptr<SofaWarpObjectGui> WPtr;

//     SofaWarpObjectGui(sofaplugin::SofaObject::SPtr node)
//     : m_ID(this)
//     , m_node(node)
//     {}

//     virtual ~SofaWarpObjectGui() { }

//     void dragAction(NodeView * /*fw*/) {}

//     void resizeAction(NodeView * /*fw*/) {
//     }

//     void menuAction(NodeView * /*fw*/) {
//     }

//     void drawTreeMenu(NodeView * fw) {
// //        auto task = getNode().lock();
// //        if (!task) return;

// //        for (auto it=task->getParams().cbegin();it!=task->getParams().cend();it++) {
// //            if (ImGui::TreeNodeEx((*it)->getName().c_str())) {
// //                draw_widget(*it);
// //                ImGui::TreePop();
// //            }
// //        }
//     }

//     void doubleClickAction(NodeView * /*fw*/) {}

//     std::string getInternalDataName() { return std::string("SofaRef"); }

//     ed::NodeId getId() const override  { return m_ID; }

//     Vec2d getSize() {
//         auto sz = ed::GetNodeSize(getId());
//         return Vec2d(sz[0]-20,sz[1]);
//     }

//     void drawHeader(NodeView * /*fw*/,double sz_x) {
//         std::string taskType = std::string("Warp-SOFA<")
//                                + m_node->getClassName()
//                                + std::string(">")
//             ;

//         double name_size = ImGui::CalcTextSize(m_node->getName().c_str()).x;
//         double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

//         // double size_x = std::max(name_size,class_template_size);
//         ImVec2 posc = ImGui::GetCursorPos();

//         ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - name_size * 0.5,
//                                    posc[1]));

//         ImGui::TextUnformatted(m_node->getName().c_str());

//         ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - class_template_size * 0.5,
//                                    posc[1] + 15));
//         ImGui::TextUnformatted(taskType.c_str());

//         ImGui::Spacing();
//         ImGui::GetWindowDrawList()->AddRectFilled(
//             ImGui::GetCursorScreenPos(),
//             ImGui::GetCursorScreenPos() + ImVec2(sz_x-20, 0),
//             ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
//     }

//     void drawPins(NodeView * fw,double sz_x) {
//     //    ImGui::Spacing();
// //        ContextParam & node_param = m_params[fw->getContextId()];
// //        ImVec2 size(node_param.size[0],node_param.size[1]);

// //        node_param.pin_size = Vec2d(0,0);

// //        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
// //                                   node_param.cursor_position[1] + node_param.header_size[1]));

//         float sz_in = 0;
//         float sz_out = 0;
//         float sz_inout = 0;

// //        double pos_y = ImGui::GetCursorPosY();
//         if (fw->show_signals()) {
//             bool has_signal = false;

//             for (auto it = m_node->getInputSignals().cbegin(); it != m_node->getInputSignals().cend(); it++) {
//                 core::BaseSignalIn::SPtr link = *it;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
//                 float calc = data_link->draw(fw, sz_x);
//                 sz_in = std::max(sz_in, calc);
//                 has_signal = true;
//             }

// //            double pos_y_signal = ImGui::GetCursorPosY();
// //            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y));

//             for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
//                 core::BaseSignalOut::SPtr link = *it;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
//                 float calc = data_link->draw(fw,sz_x);
//                 sz_out = std::max(sz_out,calc);
//                 has_signal = true;
//             }

// //            double y_signal_out = ImGui::GetCursorPosY();
// //            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(pos_y_signal,y_signal_out)));
//             if (has_signal) {
//                 ImGui::GetWindowDrawList()->AddRectFilled(
//                         ImGui::GetCursorScreenPos(),
//                         ImGui::GetCursorScreenPos() + ImVec2(sz_x, 0),
//                         ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

//                 ImGui::Spacing();
//             }
//         }

//         if (fw->show_data_links()) {
//             for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
//                 core::BaseDataLinkInOut::SPtr link = *it;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
//                 float calc = data_link->draw(fw,sz_x);
//                 sz_inout = std::max(sz_inout,calc);
//             }

// //            double pos_y_inout = ImGui::GetCursorPosY();

//             for (auto it = m_node->getDataListInput().cbegin(); it != m_node->getDataListInput().cend(); it++) {
//                 core::BaseDataListInput::SPtr link = *it;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
//                 float calc = data_link->draw(fw, sz_x);
//                 sz_in = std::max(sz_in, calc);
//             }

//             for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
//                 core::BaseDataLinkIn::SPtr link = *it;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
//                 float calc = data_link->draw(fw,sz_x);
//                 sz_in = std::max(sz_in,calc);
//             }

// //            double height_in = ImGui::GetCursorPosY();
// //            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

//             for (auto it=m_node->getDataOut().cbegin();it!=m_node->getDataOut().cend();it++) {
//                 core::BaseDataOut::SPtr link = *it;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
//                 float calc = data_link->draw(fw,sz_x);
//                 sz_out = std::max(sz_out,calc);
//             }

//             for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
//                 core::BaseDataLinkOut::SPtr link = *it;
// //                if (! is_hidden(link.get())) continue;

//                 NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
//                 float calc = data_link->draw(fw,sz_x);
//                 sz_out = std::max(sz_out,calc);
//             }

// //            double height_out = ImGui::GetCursorPosY();
// //            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(height_in,height_out)));
//         }
//     }

//     void update_links() {
//         for (auto it=m_node->getDataOut().cbegin();it!=m_node->getDataOut().cend();it++) {
//             core::BaseDataOut::SPtr link = *it;
//             DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
//             data_link->update_links();
//         }

//         for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
//             core::BaseDataLinkInOut::SPtr link = *it;
//             DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
//             data_link->update_links();
//         }

//         for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
//             core::BaseDataLinkIn::SPtr link = *it;
//             DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
//             data_link->update_links();
//         }

//         for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
//             core::BaseDataLinkOut::SPtr link = *it;
//             DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
//             data_link->update_links();
//         }

//         for (auto it=m_node->getDataListInput().cbegin();it!=m_node->getDataListInput().cend();it++) {
//             core::BaseDataListInput::SPtr link = *it;
//             DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
//             data_link->update_links();
//         }

//         for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
//             core::BaseSignalIn::SPtr link = *it;
//             SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
//             data_link->update_links();
//         }

//         for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
//             core::BaseSignalOut::SPtr link = *it;
//             SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
//             data_link->update_links();
//         }
//     }

//     void getPins(NodeView * fw,std::vector<NodePinGui*> & c) override {
//         for (auto it=m_node->getDataOut().cbegin();it!=m_node->getDataOut().cend();it++) {
//             core::BaseDataOut::SPtr link = *it;
//             DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }

//         for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
//             core::BaseDataLinkInOut::SPtr link = *it;
//             DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }

//         for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
//             core::BaseDataLinkIn::SPtr link = *it;
//             DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }

//         for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
//            core::BaseDataLinkOut::SPtr link = *it;
//             DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }

//         for (auto it=m_node->getDataListInput().cbegin();it!=m_node->getDataListInput().cend();it++) {
//             core::BaseDataListInput::SPtr link = *it;
//             DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }

//         for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
//             core::BaseSignalIn::SPtr link = *it;
//             SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }

//         for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
//             core::BaseSignalOut::SPtr link = *it;
//             SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
//             if (fw->isConnected(data_link.get())) c.push_back(data_link.get());
//         }
//     }

//     void getLinks(std::vector<LinkGui*> & c) {
//         for (auto it=m_node->getDataOut().cbegin();it!=m_node->getDataOut().cend();it++) {
//             core::BaseDataOut::SPtr link = *it;
//             DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
//             data_link->getLinks(c);
//         }

//         for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
//             core::BaseDataLinkInOut::SPtr link = *it;
//             DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
//             data_link->getLinks(c);
//         }

//         for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
//             core::BaseDataLinkIn::SPtr link = *it;
//             DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
//             data_link->getLinks(c);
//         }

//         for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
//            core::BaseDataLinkOut::SPtr link = *it;
//             DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
//             data_link->getLinks(c);
//         }

//         for (auto it=m_node->getDataListInput().cbegin();it!=m_node->getDataListInput().cend();it++) {
//             core::BaseDataListInput::SPtr link = *it;
//             DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
//             data_link->getLinks(c);
//         }

//         for (auto it=m_node->getInputSignals().cbegin();it!=m_node->getInputSignals().cend();it++) {
//             core::BaseSignalIn::SPtr link = *it;
//             SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
//             data_link->getLinks(c);
//         }

//         for (auto it=m_node->getOutputSignals().cbegin();it!=m_node->getOutputSignals().cend();it++) {
//             core::BaseSignalOut::SPtr link = *it;
//             SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
//             data_link->getLinks(c);
//         }
//     }

//     Vec4f getColor(NodeView * fw) {
//         return fw->get_task_color();;
//     }

//     void draw(NodeView * fw, double x, double y,double sz_x) {
//         Vec4f c = getColor(fw);

//         ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
//         ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

//         ed::BeginNode(m_ID);

//         ed::SetNodePosition(getId(), ImVec2(x,y));
//         // // ImVec2 posc = ImGui::GetCursorPos();
//         // // node_param.cursor_position = Vec2d(posc.x,posc.y);
//         ImGui::Dummy(ImVec2(sz_x-10,0));

//         drawHeader(fw,sz_x);
//         drawPins(fw,sz_x-10);

//         ed::EndNode();

//         ImGui::PopStyleVar();
//         ed::PopStyleColor();
//     }

// private:
//     ed::NodeId m_ID;
//     sofaplugin::BaseAssistSofaObject::SPtr m_node;
// };

class SofaWrapperGui : public NodePinGui {
public:

    SofaWrapperGui(sofaplugin::SofaParamsWrapper::WPtr wrapper)
    : m_owner(wrapper)
    , m_pin_in(this)
    , m_pin_out(this)
    {}

    float draw(NodeView * fw,unsigned sz) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        double calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        float posX = ImGui::GetCursorPosX();

        m_pin_in.draw(fw);
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + (sz - calc) * 0.5);
        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);

        ImGui::SetCursorPosX(posX + sz - 35);
        m_pin_out.draw(fw);

        return calc;
    }

    core::BaseConnectable::WPtr getBaseConnectable(PinType ) override { return m_owner; }

    const std::type_info & getTypeInfo() const override { return m_owner.lock()->getTypeInfo(); }

    ed::PinId getInPinId() override { return m_pin_in.getId(); }

    ed::PinId getOutPinId() override { return m_pin_out.getId(); }

    GuiPinData * getPinDataIn() override { return &m_pin_in; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

private:
    sofaplugin::SofaParamsWrapper::WPtr m_owner;
    PinIn m_pin_in;
    PinDataOut m_pin_out;
};


}


