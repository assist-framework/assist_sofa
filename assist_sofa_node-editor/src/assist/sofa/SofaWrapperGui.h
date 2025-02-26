#pragma once

#include <assist/visual/drawing/PinGui.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/sofaplugin/SofaObject.h>

namespace assist::visual {

class BaseSofaObjectRefGui : public NodeActionGui {
public:
    typedef std::shared_ptr<BaseSofaObjectRefGui> SPtr;
    typedef std::weak_ptr<BaseSofaObjectRefGui> WPtr;


    virtual Vec2d getSize() = 0 ;

    virtual void draw(NodeView * fw, double x, double y,double sz_x) = 0;

    virtual void getLinks(std::vector<LinkGui*> & c) = 0;

    virtual void update_links() = 0;
};


class SofaWarpObjectGui : public BaseSofaObjectRefGui {
public:

    typedef std::shared_ptr<SofaWarpObjectGui> SPtr;
    typedef std::weak_ptr<SofaWarpObjectGui> WPtr;

    SofaWarpObjectGui(sofaplugin::BaseSofaObjectWrapper * node)
    : m_ID(this)
    , m_node(node)
    {}

    virtual ~SofaWarpObjectGui() { }

    void dragAction(NodeView * /*fw*/) {}

    void resizeAction(NodeView * /*fw*/) {
    }

    void menuAction(NodeView * /*fw*/) {
    }

    void drawTreeMenu(NodeView * fw) {}

    void doubleClickAction(NodeView * /*fw*/) {}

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

    void drawHeader(NodeView * fw,double sz_x) {}

    void drawPins(NodeView * fw,double sz_x) {}

    void update_links() {}

    void getLinks(std::vector<LinkGui*> & c) {}

    Vec4f getColor(NodeView * fw) {}

    void draw(NodeView * fw, double x, double y,double sz_x) {}

private:
    ed::NodeId m_ID;
    sofaplugin::BaseSofaObjectWrapper * m_node;
};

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

private:
    sofaplugin::SofaParamsWrapper::WPtr m_owner;
    PinIn m_pin_in;
    PinDataOut m_pin_out;
};


}


