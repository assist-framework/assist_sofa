#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/WidgetNodeConfig.h>
#include <assist/sofaplugin/AssistSofaOwner.h>
#include <assist/sofa/SofaWrapperGui.h>

namespace assist::visual {

class SofaObjectRefGui : public NodeActionGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaObjectRefGui> SPtr;
    typedef std::weak_ptr<SofaObjectRefGui> WPtr;

    SofaObjectRefGui(sofa::core::objectmodel::BaseObject * node,sofaplugin::AssistSofaOwner * owner)
    : m_ID(this)
    , m_node(node)
    , m_owner(owner)
    {}

    virtual ~SofaObjectRefGui() { }

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    void menuAction(NodeView * /*fw*/) {
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",m_node->getName().c_str());
            ImGui::Separator();

            for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                bool exported = m_owner->is_exported(*it);
                if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                    if (exported) m_owner->export_data(*it);
                    else m_owner->hide_data(*it);
                }
            }

            ImGui::EndPopup();
        }
    }

    void doubleClickAction(NodeView * /*fw*/) {}

    std::string getInternalDataName() { return std::string("SofaRef"); }

    inline ed::NodeId getId() const { return m_ID; }


    Vec2d getSize() {
        std::string taskType = std::string("SOFA<") +
                               m_node->getClassName()
                               + std::string(">")
            ;

        auto name_size = ImGui::CalcTextSize(m_node->getName().c_str());
        auto class_template_size = ImGui::CalcTextSize(taskType.c_str());

        double sz_y = name_size.y+class_template_size.y+25;
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            if (m_owner->is_exported(*it)) sz_y += name_size.y+5;
        }


        return Vec2d(std::max(name_size.x,class_template_size.x+15),
                     sz_y);
    }

    void drawHeader(NodeView * fw,double sz_x) {
        std::string taskType = std::string("SOFA<") +
                               m_node->getClassName()
                               + std::string(">")
            ;

        double name_size = ImGui::CalcTextSize(m_node->getName().c_str()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - name_size * 0.5,
                                   posc[1]));

        ImGui::TextUnformatted(m_node->getName().c_str());

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - class_template_size * 0.5,
                                   posc[1] + 15));
        ImGui::TextUnformatted(taskType.c_str());

        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(sz_x-20, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    void drawPins(NodeView * fw,double sz_x) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = m_owner->getWrapper(*it).lock();
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get_or_create<NodePinGui, SofaWrapperGui>(wrapper);
            data_link->draw(fw, sz_x);
            // sz_in = std::max(sz_in, calc);
            // has_signal = true;
        }

        // auto node = m_node.lock();
        // if (!node) return;

        // //    ImGui::Spacing();
        // ContextParam & node_param = m_params[fw->getContextId()];
        // ImVec2 size(node_param.size[0],node_param.size[1]);

        // node_param.pin_size = Vec2d(0,0);

        // ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
        //                            node_param.cursor_position[1] + node_param.header_size[1]));

        // float sz_in = 0;
        // float sz_out = 0;
        // float sz_inout = 0;

        // double pos_y = ImGui::GetCursorPosY();
        // if (fw->show_signals()) {
        //     bool has_signal = false;

        //     for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
        //         core::BaseSignalIn::SPtr link = *it;


        //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link,this);
        //         float calc = data_link->draw(fw, size.x);
        //         sz_in = std::max(sz_in, calc);
        //         has_signal = true;
        //     }

        //     double pos_y_signal = ImGui::GetCursorPosY();
        //     ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y));

        //     // for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        //     //     core::BaseSignalOut::SPtr link = *it;
        //     //     if (link->internalData().has<LinkHideOut>()) continue;

        //     //     NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
        //     //     float calc = data_link->draw(fw,size.x);
        //     //     sz_out = std::max(sz_out,calc);
        //     //     has_signal = true;
        //     // }

        //     double y_signal_out = ImGui::GetCursorPosY();
        //     ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(pos_y_signal,y_signal_out)));
        //     if (has_signal) {
        //         ImGui::GetWindowDrawList()->AddRectFilled(
        //             ImGui::GetCursorScreenPos(),
        //             ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
        //             ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

        //         ImGui::Spacing();
        //     }
        // }

        // if (fw->show_data_links()) {
        //     for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        //         core::BaseDataLinkInOut::SPtr link = *it;
        //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
        //         float calc = data_link->draw(fw,size.x);
        //         sz_inout = std::max(sz_inout,calc);
        //     }

        //     double pos_y_inout = ImGui::GetCursorPosY();

        //     for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        //         core::BaseParameter::SPtr param = *it;

        //         ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
        //         float calc = data_link->draw(fw, size.x);
        //         sz_in = std::max(sz_in, calc);
        //     }
        //     for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
        //         core::BaseDataListInput::SPtr link = *it;
        //         if (link->internalData().has<LinkHideIn>()) continue;

        //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link,this);
        //         float calc = data_link->draw(fw, size.x);
        //         sz_in = std::max(sz_in, calc);
        //     }

        //     for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        //         core::BaseDataLinkIn::SPtr link = *it;
        //         if (link->internalData().has<LinkHideIn>()) continue;

        //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
        //         float calc = data_link->draw(fw,size.x);
        //         sz_in = std::max(sz_in,calc);
        //     }

        //     double height_in = ImGui::GetCursorPosY();
        //     ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

        //     for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        //         core::BaseParameter::SPtr param = *it;

        //         ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
        //         float calc = data_link->draw(fw, size.x);
        //         sz_out = std::max(sz_out, calc);
        //     }

        //     for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        //         core::BaseDataLinkOut::SPtr link = *it;
        //         if (link->internalData().has<LinkHideOut>()) continue;

        //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
        //         float calc = data_link->draw(fw,size.x);
        //         sz_out = std::max(sz_out,calc);
        //     }

        //     double height_out = ImGui::GetCursorPosY();
        //     ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(height_in,height_out)));
        // }

        // // if (fw->show_tasks()) {
        // //     ImGui::GetWindowDrawList()->AddRectFilled(
        // //         ImGui::GetCursorScreenPos(),
        // //         ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
        // //         ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        // //     m_task_hovered = NULL;
        // //     for(unsigned t=0;t<node->getTasks().size();t++) {
        // //         core::LocalTask* task = node->getTasks()[t].get();
        // //         double name_size = ImGui::CalcTextSize(task->getName().c_str()).x;

        // //         ImGuiID id = (long) task;
        // //         ImGui::PushID(id);
        // //         bool selected = false;
        // //         ImGui::SetCursorPosX(node_param.cursor_position[0]);
        // //         ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
        // //         ImGui::SameLine();
        // //         if (ImGui::IsItemHovered()) m_task_hovered = task;
        // //         ImGui::SetCursorPosX(node_param.cursor_position[0]);
        // //         if (task->isValid())
        // //             ImGui::TextColored(ImVec4(0,250,0,255), "%s", task->getName().c_str());
        // //         else
        // //             ImGui::TextColored(ImVec4(250,0,0,255), "%s", task->getName().c_str());
        // //         ImGui::PopID();
        // //     }
        // // }

        // double sizeX = std::max(sz_in + sz_out + 100, sz_inout + 70);
        // node_param.pin_size = Vec2d(sizeX,ImGui::GetCursorPosY() - pos_y);
    }

    void update_links() {
        // auto node = m_node.lock();
        // if (!node) return;

        // for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        //     core::BaseParameter::SPtr param = *it;
        //     ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        //     pin_in->update_links();

        //     ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        //     pin_out->update_links();
        // }

        // for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        //     core::BaseDataLinkInOut::SPtr link = *it;
        //     DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
        //     data_link->update_links();
        // }

        // for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        //     core::BaseDataLinkIn::SPtr link = *it;
        //     DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
        //     data_link->update_links();
        // }

        // for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        //     core::BaseDataLinkOut::SPtr link = *it;
        //     DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
        //     data_link->update_links();
        // }

        // for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        //     core::BaseDataListInput::SPtr link = *it;
        //     DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link,this);
        //     data_link->update_links();
        // }

        // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        //     core::BaseSignalIn::SPtr link = *it;
        //     SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link,this);
        //     data_link->update_links();
        // }

        // // for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        // //     core::BaseSignalOut::SPtr link = *it;
        // //     SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
        // //     data_link->update_links();
        // // }
    }

    void getLinks(std::vector<LinkGui*> & c) {
        // auto node = m_node.lock();
        // if (!node) return;

        // for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        //     core::BaseParameter::SPtr param = *it;
        //     ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        //     pin_in->getLinks(c);

        //     ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        //     pin_out->getLinks(c);
        // }

        // for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        //     core::BaseDataLinkInOut::SPtr link = *it;
        //     DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
        //     data_link->getLinks(c);
        // }

        // for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        //     core::BaseDataLinkIn::SPtr link = *it;
        //     DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
        //     data_link->getLinks(c);
        // }

        // for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        //     core::BaseDataLinkOut::SPtr link = *it;
        //     DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
        //     data_link->getLinks(c);
        // }

        // for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        //     core::BaseDataListInput::SPtr link = *it;
        //     DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link,this);
        //     data_link->getLinks(c);
        // }

        // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        //     core::BaseSignalIn::SPtr link = *it;
        //     SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link,this);
        //     data_link->getLinks(c);
        // }

        // // for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        // //     core::BaseSignalOut::SPtr link = *it;
        // //     SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
        // //     data_link->getLinks(c);
        // // }
    }

    void draw(NodeView * fw, double x, double y,double sz_x) {
        // ContextParam & node_param = m_params[fw->getContextId()];

        //    auto alpha = fw->p_alpha.getValue();
        Vec4f c = fw->getColor(getId());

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

private:
    ed::NodeId m_ID;
    sofa::core::objectmodel::BaseObject * m_node;
    sofaplugin::AssistSofaOwner * m_owner;

};


}

