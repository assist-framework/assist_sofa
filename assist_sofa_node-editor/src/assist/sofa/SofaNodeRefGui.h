#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofaplugin/AssistSofaOwner.h>

namespace assist::visual {

class SofaNodeRefGui : public NodeActionGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaNodeRefGui> SPtr;
    typedef std::weak_ptr<SofaNodeRefGui> WPtr;

    SofaNodeRefGui(sofa::simulation::Node * node, sofaplugin::AssistSofaOwner * owner)
    : m_ID(this)
    , m_node(node)
    , m_owner(owner)
    , m_expanded(false)
    {}

    virtual ~SofaNodeRefGui() { }

    void drawHeader(NodeView * fw,double sz_x) {
        std::string taskType = std::string("SOFA<") +
                               m_node->getClassName()
                               + std::string(">")
            ;

        ImVec2 posc = ImGui::GetCursorPos();

        ImGui::PushID(&m_expanded);
        if (isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
        }
        ImGui::PopID();
        ImGui::SameLine();

        double name_size = ImGui::CalcTextSize(m_node->getName().c_str()).x;
        double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

        // double size_x = std::max(name_size,class_template_size);
        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - name_size * 0.5,
                                   posc[1]));

        ImGui::TextUnformatted(m_node->getName().c_str());

        ImGui::SetCursorPos(ImVec2(posc[0] + sz_x * 0.5 - class_template_size * 0.5,
                                   posc[1] + 15));
        ImGui::TextUnformatted(taskType.c_str());

        // ImGui::Spacing();
        // ImGui::GetWindowDrawList()->AddRectFilled(
        //     ImGui::GetCursorScreenPos(),
        //     ImGui::GetCursorScreenPos() + ImVec2(size_x, 0),
        //     ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    void drawPins(NodeView * fw, double sz_x) {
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

    Vec2d getSize() {
        std::string taskType = std::string("NODE<") +
                               m_node->getClassName()
                               + std::string(">")
            ;

        auto name_size = ImGui::CalcTextSize(m_node->getName().c_str());
        auto class_template_size = ImGui::CalcTextSize(taskType.c_str());

        double sz_x = std::max(name_size.x,class_template_size.x+5);
        double sz_y = name_size.y+class_template_size.y+25;


        if (isExpanded()) {
            sofa::simulation::Node * sofa_root = m_node;
            auto &obj = sofa_root->object;
            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;

                auto object = getObject(obj[i].get());
                auto sz = object->getSize();
                sz_x = std::max(sz[0]+10,sz_x);
                sz_y += sz[1];
            }
            auto &child = sofa_root->child;
            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getNode(child[i].get());
                auto sz = node->getSize();
                sz_x = std::max(sz[0]+10,sz_x);
                sz_y += sz[1];
            }
        }

        return Vec2d(sz_x,sz_y);
    }

    void draw(NodeView * fw, double x, double y,double sz_x) {
        // ContextParam & node_param = m_params[fw->getContextId()];

        // Vec2d size = getSize();

        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(30,0,0,255));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 255);

        ed::BeginNode(m_ID);

        ed::SetNodePosition(getId(), ImVec2(x,y));
        // node_param.cursor_position = Vec2d(posc.x,posc.y);
        // ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));


        drawHeader(fw,sz_x);
        ImGui::Dummy(ImVec2(sz_x-15,0));

        // ImVec2 posHeader = ImGui::GetCursorPos();

        if (!isExpanded())
            drawPins(fw,sz_x);

        ed::EndNode();

        ImGui::PopStyleVar();
        ed::PopStyleColor();

        if (isExpanded()) {
            sofa::simulation::Node * sofa_root = m_node;

            auto &obj = sofa_root->object;
            auto &child = sofa_root->child;

            double pos_y=50;
            for (unsigned i=0;i<obj.size();i++) {
                if (obj[i] == NULL) continue;
                if (obj[i]->getClassName()=="RequiredPlugin") continue;
                auto object = getObject(obj[i].get());
                auto sz = object->getSize();
                object->draw(fw,x+15,y+pos_y,sz_x-30);
                pos_y += sz[1];
            }

            for (unsigned i=0;i<child.size();i++) {
                if (child[i] == NULL) continue;

                auto node = getNode(child[i].get());
                auto sz = node->getSize();
                node->draw(fw,x+15,y+pos_y,sz_x-30);
                pos_y += sz[1];
            }

            ImVec2 pos0(x,y);
            // // ImVec2 pos = ImGui::GetCursorPos();
            ImVec2 pos_end(pos0[0]+sz_x,pos0[1]+pos_y);

            auto drawList  = ImGui::GetWindowDrawList();
            auto& editorStyle = ed::GetStyle();
            drawList->AddRectFilled(pos0,pos_end,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
            drawList->AddRect(pos0,pos_end,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
        }
    }

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {}

    void menuAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    std::string getInternalDataName() { return std::string("SofaNodeRef"); }

    inline ed::NodeId getId() const { return m_ID; }

    bool isExpanded() const { return m_expanded; }

    void group() { m_expanded = false; }

    void expand() { m_expanded = true; }

private:
    ed::NodeId m_ID;
    sofa::simulation::Node * m_node;
    sofaplugin::AssistSofaOwner * m_owner;
    bool m_expanded;
    std::map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<SofaObjectRefGui> > m_sofa_object;
    std::map<sofa::simulation::Node *,std::shared_ptr<SofaNodeRefGui> > m_sofa_nodes;

    SofaObjectRefGui::SPtr getObject(sofa::core::objectmodel::BaseObject::SPtr obj) {
        auto it = m_sofa_object.find(obj.get());
        if (it == m_sofa_object.cend()) {
            std::shared_ptr<SofaObjectRefGui> gui(new SofaObjectRefGui(obj.get(),m_owner));
            m_sofa_object[obj.get()] = gui;
            return gui;
        }
        return it->second;
    }

    SofaNodeRefGui::SPtr getNode(sofa::simulation::Node::SPtr obj) {
        auto it = m_sofa_nodes.find(obj.get());
        if (it == m_sofa_nodes.cend()) {
            std::shared_ptr<SofaNodeRefGui> gui(new SofaNodeRefGui(obj.get(),m_owner));
            m_sofa_nodes[obj.get()] = gui;
            return gui;
        }
        return it->second;
    }

};


}

