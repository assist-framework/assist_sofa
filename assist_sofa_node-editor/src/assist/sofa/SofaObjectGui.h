#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>

namespace assist::visual {


class SofaObjectGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    virtual ~SofaObjectGui() { }

    void drawHeader(NodeView * fw);

    void drawPins(NodeView * fw);

    void drawTreeMenu(NodeView * fw) {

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

    void draw(NodeView * fw) override;

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override {
        if (ImGui::BeginPopup("Node Menu")) {
            ImGui::Text("%s",m_node.lock()->getName().c_str());
            ImGui::Separator();

            // ActionMenuFactory::draw_as_tree(m_node.lock());

            ImGui::EndPopup();
        }
    }

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode::WPtr getNode() { return m_node; }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

    void draw_resize(NodeView * fw);

    BaseWidget::SPtr getWidget();

    void renderWidget(int , NodeView * ) override;

    // void save_pin_export(core::helper::TreeElement::SPtr e);

private:
    sofaplugin::SofaObject::WPtr m_node;
    float m_right_column;
    core::LocalTask * m_task_hovered;
    double m_click_time;
    bool m_resizing[4];
    ResizeAreaGui<SofaObjectGui> m_resize;

protected:
    SofaObjectGui(sofaplugin::SofaObject::WPtr node)
    : m_node(node)
    , m_task_hovered(NULL)
    , m_resize(this) {}


    Vec4f getColor(NodeView * fw);

};


}

