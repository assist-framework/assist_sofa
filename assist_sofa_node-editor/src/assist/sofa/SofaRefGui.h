#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>

namespace assist::visual {

class SofaRefGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    SofaRefGui(sofa::core::objectmodel::BaseObject * node)
        : m_node(node)
        , m_task_hovered(NULL)
        , m_resize(this) {}

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    virtual ~SofaRefGui() { }

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    void draw(NodeView * fw) override;

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

    void draw_resize(NodeView * fw);

    BaseWidget::SPtr getWidget();

    void renderWidget(int , NodeView * ) override;

    void save_pin_export(core::helper::TreeElement::SPtr e);

    core::BaseNode::WPtr getNode() override {
        return core::BaseNode::WPtr();
    }


private:
    sofa::core::objectmodel::BaseObject * m_node;
    float m_right_column;
    core::LocalTask * m_task_hovered;
    double m_click_time;
    bool m_resizing[4];
    ResizeAreaGui<SofaRefGui> m_resize;

protected:


};


}

