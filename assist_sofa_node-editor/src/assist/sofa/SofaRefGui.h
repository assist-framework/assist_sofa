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
        , m_task_hovered(NULL)
        , m_resize(this) {}

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    virtual ~SofaRefGui() { }

    void drawHeader(NodeView * fw);

    void drawPins(NodeView * fw);

    void draw(NodeView * fw);

    void update_links();

    void getLinks(std::vector<LinkGui*> & );

    void dragAction(NodeView * /*fw*/);

    void resizeAction(NodeView * /*fw*/);

    void menuAction(NodeView * fw);

    void doubleClickAction(NodeView * /*fw*/);

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

    void draw_resize(NodeView * fw);

    void save_pin_export(core::helper::TreeElement::SPtr e);

    inline ed::NodeId getId() const { return m_ID; }

    void resize(const std::string & cid,double w,double h) {
        if (w<m_minimum_size[0]) w = m_minimum_size[0];
        if (h<m_minimum_size[1]) h = m_minimum_size[1];

        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    inline double width(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_minimum_size[0];

        return it->second.size[0];
    }

    inline double height(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_minimum_size[1];

        return it->second.size[1];
    }

    inline Vec2d getSize(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_minimum_size;
        return it->second.size;
    }

    inline Vec2d getPosition(const std::string & cid) const {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();
        return it->second.position;
    }

    inline void setPositionX(const std::string & cid,double x) {
        m_params[cid].position[0] = x;
    }

    inline void setPositionY(const std::string & cid,double y) {
        m_params[cid].position[1] = y;
    }

    virtual void setPosition(const std::string & cid,double x,double y) {
        m_params[cid].position = Vec2d(x,y);
    }

    virtual void translate(const std::string & cid,const Vec2d & t) {
        m_params[cid].position += t;
    }

    void setPosition(const std::string & cid,const Vec2d & size) {
        setPosition(cid,size[0],size[1]);
    }

private:
    sofa::core::objectmodel::BaseObject * m_node;
    float m_right_column;
    core::LocalTask * m_task_hovered;
    double m_click_time;
    bool m_resizing[4];
    ResizeAreaGui<SofaRefGui> m_resize;
    ed::NodeId m_ID;
    std::map<std::string,ContextParam> m_params;
    Vec2d m_minimum_size;

protected:


};


}

