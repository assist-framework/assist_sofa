#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/NodeView.h>
#include <assist/sofaplugin/AssistSofaContext.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::visual {

class SofaObjectRefGui : public NodeActionGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<SofaObjectRefGui> SPtr;
    typedef std::weak_ptr<SofaObjectRefGui> WPtr;

    SofaObjectRefGui(sofa::core::objectmodel::BaseObject * node)
    : m_ID(this)
    , m_node(node)
    {}

    virtual ~SofaObjectRefGui() { }

    virtual void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) {}
    virtual void deleteNode() {}
    virtual core::BaseNode::SPtr duplicate(NodeView * fw) { return NULL; }
    virtual void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr>  & parentMap) {}
    virtual void renderWidget(int tabs_y, NodeView * fw) {}

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    void menuAction(NodeView * /*fw*/) {
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",m_node->getName().c_str());
            ImGui::Separator();

            auto & wrappers = sofaplugin::SofaFactory::getWrapper(m_node);
            if (wrappers.cbegin() != wrappers.cend()) {
                if (ImGui::BeginMenu("Warp")) {
                    for (auto it = wrappers.cbegin();it!=wrappers.cend();it++) {
                        if (ImGui::MenuItem((*it)->getName().c_str())) {
                            std::cout << "WARP" << std::endl;
                        }
                    }
                    ImGui::EndMenu();
                }
            }

            for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                bool exported = sofaplugin::AssistSofaContext::is_exported(*it);
                if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                    if (exported) sofaplugin::AssistSofaContext::export_wrapper(*it);
                    else sofaplugin::AssistSofaContext::delete_wrapper(*it);
                }
            }

            ImGui::EndPopup();
        }
    }

    void drawTreeMenu(NodeView * fw) {}

    void doubleClickAction(NodeView * /*fw*/) {
        class SofaWidget : public visual::BaseWidget {
        public:

            SofaWidget(sofa::core::objectmodel::BaseObject * w) : m_node(w) {}

            bool isValid() override { return true; }

            void draw(float w, float h) override {
                for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
                    if (ImGui::TreeNode((*it)->getName().c_str())) {

                        ImGui::TreePop();
                    }
                }
            }

        protected:
            sofa::core::objectmodel::BaseObject * m_node;
        };

        visual::BaseWidget::SPtr sofaw(new SofaWidget(m_node));
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) mw->addPopupWidget(sofaw,m_node->getPathName());
    }

    std::string getInternalDataName() { return std::string("SofaRef"); }

    inline ed::NodeId getId() const { return m_ID; }


    Vec2d getSize() {
        auto sz = ed::GetNodeSize(getId());
        return Vec2d(sz[0]-20,sz[1]);
        // std::string taskType = std::string("SOFA<") +
        //                        m_node->getClassName()
        //                        + std::string(">")
        //     ;

        // auto name_size = ImGui::CalcTextSize(m_node->getName().c_str());
        // auto class_template_size = ImGui::CalcTextSize(taskType.c_str());

        // double sz_y = name_size.y+class_template_size.y+25;
        // for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
        //     if (m_owner->is_exported(*it)) sz_y += name_size.y+5;
        // }


        // return Vec2d(std::max(name_size.x,class_template_size.x+15),
        //              sz_y);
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
            auto wrapper = sofaplugin::AssistSofaContext::getWrapper(*it).lock();
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get_or_create<NodePinGui, SofaWrapperGui>(wrapper);
            data_link->draw(fw, sz_x);
        }
    }

    void update_links() {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::AssistSofaContext::getWrapper(*it).lock();
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get<NodePinGui>();
            if (data_link) data_link->update_links();
        }
    }

    void getLinks(std::vector<LinkGui*> & c) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::AssistSofaContext::getWrapper(*it).lock();
            if( wrapper==NULL) continue;

            NodePinGui::SPtr data_link = wrapper->internalData().get<NodePinGui>();
            if (data_link) data_link->getLinks(c);
        }
    }

    Vec4f getColor(NodeView * fw) {
        if (getId() == fw->getGroupingGroup()) return Vec4f(0,255,0,255);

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

private:
    ed::NodeId m_ID;
    sofa::core::objectmodel::BaseObject * m_node;
};


}

