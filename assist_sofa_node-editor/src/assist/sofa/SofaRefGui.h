#pragma once

#include <assist/sofaplugin/SofaObject.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>

namespace assist::visual {

class SofaRefGui : public NodeActionGui {
    friend class NodeGuiFactory;

public:

    SofaRefGui(sofa::core::objectmodel::BaseObject * node)
        : m_ID(this)
        , m_node(node)
        // , m_task_hovered(NULL)
        // , m_resize(this)
    {}

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    virtual ~SofaRefGui() { }

    Vec2d drawHeader(NodeView * fw, ImVec2 posc);

    Vec2d drawPins(NodeView * fw, ImVec2 posc);

    Vec2d draw(NodeView * fw,double x,double y);

    void update_links();

    void getLinks(std::vector<LinkGui*> & );

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {}

    void menuAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    std::string getInternalDataName() { return std::string("SofaRef"); }

    inline ed::NodeId getId() const { return m_ID; }


private:
    sofa::core::objectmodel::BaseObject * m_node;
    ed::NodeId m_ID;


protected:


};


}

