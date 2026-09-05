#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/VisualFactory.h>

namespace assist::visual {

class SofaObjectRefGui;

class SofaObjectFrameNode {
public:
    explicit SofaObjectFrameNode(SofaObjectRefGui* state);
    ~SofaObjectFrameNode();
    SofaObjectFrameNode(SofaObjectFrameNode&&) noexcept;
    SofaObjectFrameNode& operator=(SofaObjectFrameNode&&) noexcept;
    Vec2d draw(BaseNodeViewer* view, double x, double y, double width, double indent);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class SocketSofaObjectAccessor_Out : public SocketData_Out {
public:
    SocketSofaObjectAccessor_Out(core::BaseDataOut * owner, NodePinGui * pin)
    : SocketData_Out(owner,pin)
    {}

    SocketIconKind iconKind() const override { return SocketIconKind::Sofa; }
};


class SofaObjectAccessorGui : public NodePinGui, public OutputPin {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    SofaObjectAccessorGui(core::BaseDataOut *  l)
        : m_owner(l)
        , m_pin_out(l, this)
    {}

    virtual ~SofaObjectAccessorGui () {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::OutputOnly;
        frame.outputSocket = &m_pin_out;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    friend class SofaObjectRefGui;
    core::BaseDataOut * m_owner;
    SocketSofaObjectAccessor_Out m_pin_out;
};



class SofaObjectRefGui : public NodeActionGui, public core::InternalData {
public:

    SofaObjectRefGui(sofaplugin::AssistSofaObjectWrapper * node)
    : m_ID(this)
    , m_node(node)
    {
        m_has_pin = false;
    }
    virtual ~SofaObjectRefGui() { }

    void dragAction(BaseNodeViewer * /*fw*/, Vec2d /*displacement*/) override {}

    void resizeAction(BaseNodeViewer * /*fw*/) override {
        // std::cout << m_node->getName() << " menu action " << std::endl;
    }

    // void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override {};

    void menuAction(BaseNodeViewer * /*fw*/) override {
        static char s_filter[256];

        ImGui::Text("%s",m_node->getName());

        ImGui::InputText("Filter", s_filter, 256);
        auto filter = visual::to_lower(s_filter);

        ImGui::Separator();

        if(ImGui::TreeNode("Pins")) {
            for (auto c : m_node->getConnectable()) {
                if (!filter.empty()) {
                    auto match = visual::to_lower(c->getName()).find(filter) != std::string::npos;
                    if (!match) continue;
                }
                auto pin = NodeEditor::toPinGui(c);
                if (!pin) continue;

                // if(pin->is_forced_visible)
                //     ImGui::BeginDisabled();

                ImGui::PushID(c);
                bool b = pin->isExplicitlyVisible();
                if (ImGui::Checkbox(c->getName(), &b)) {
                    pin->setVisible(b);
                }

                ImGui::PopID();

                // if(pin->is_forced_visible)
                //     ImGui::EndDisabled();

                // bool exported = m_show_sofa.contains(c);
                // if (ImGui::Checkbox((*it)->getName().c_str(), &exported)) {
                //     if (exported) m_show_sofa.insert(c);
                //     else m_show_sofa.erase(c);
                // }
            }
            ImGui::TreePop();
        }
    }

    void drawTreeMenu(BaseNodeViewer * /*fw*/) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        std::string path = m_node->getSofa()->getPathName();

        if (mw) {
            mw->addPopupWidget([this]() {
                visual::TabViewFactory::invoke(m_node);
                return true;
            },path);
        }
    }

    std::string getInternalDataName() { return std::string("SofaRef"); }

    ed::NodeId getId() const override { return m_ID; }





    Iterable<BaseSocket> input_sockets() {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto s : m_node->getConnectable()) {
            if (auto pin = NodeEditor::toPinGui(s)) {
                res.add(pin->input_sockets());
            }
        }

        return res;
    }

    Iterable<BaseSocket> output_sockets() {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto s : m_node->getConnectable()) {
            if (auto pin = NodeEditor::toPinGui(s)) {
                res.add(pin->output_sockets());
            }
        }

        return res;
    }

    void get_links(std::unordered_set<LinkGui*> & links) {
        for (auto it=m_node->getDataFields().cbegin();it!=m_node->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(*it);
            if( wrapper==NULL) continue;

            auto data_link = NodeEditor::toPinGui(wrapper);
            if (data_link) data_link->get_links(links);
        }

        if (auto node = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(m_node)) {
            for (auto it=node->getDataIn().cbegin();it!=node->getDataIn().cend();it++) {
                auto data_link = NodeEditor::toPinGui(*it);
                data_link->get_links(links);
            }
            for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
                auto data_link = NodeEditor::toPinGui(*it);
                data_link->get_links(links);
            }

            for (auto link : node->core::BaseLinkContainer::getLinks()) {
                auto data_link = NodeEditor::toPinGui(link);
                data_link->get_links(links);
            }
            for(core::BaseLocalTask* task : node->getTasks()) {
                auto task_link = NodeEditor::toPinGui(task);
                if(!task_link) continue;

                task_link->get_links(links);
            }
        }
    }

    Vec4f getColor(BaseNodeViewer * fw) {
        return fw->get_task_color();
    }



    void export_pin(core::BaseConnectable* c) { m_hidden_assist.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_hidden_assist.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_hidden_assist.find(c) == m_hidden_assist.cend(); }

    sofaplugin::AssistSofaObjectWrapper * getNode() { return m_node; }

private:
    friend class SofaObjectFrameNode;
    ed::NodeId m_ID;
    sofaplugin::AssistSofaObjectWrapper * m_node;
    std::set<core::BaseConnectable*> m_hidden_assist;
    // std::set<sofaplugin::SofaParamsWrapper*> m_show_sofa;
    bool m_has_pin;
};

}
