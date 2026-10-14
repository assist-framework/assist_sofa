#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/visual/Utils.h>
#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>

namespace assist::visual {

class SofaNodeRefGui : public virtual BaseNodeGui, public virtual ExpandableNodeGui {
public:

    Params<bool> p_detached;

    SofaNodeRefGui(sofaplugin::AssistSofaNodeWrapper * node)
    : BaseNodeGui()
    , ExpandableNodeGui()
    , p_detached(_init("detached","Draw node detached"))
    , m_node(node)
    , m_in_tree(this) {
        setLayout(FrameNodeLayout::TreeRoot);
        p_detached.add_callback([this](){
            p_size.setValue({0,0});
            m_header_size = {0,0};
            m_node->setDetached(p_detached.getValue());
        });

        for (auto c : node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if (!data_link) continue;
            data_link->setVisible(false);
        }
    }

    ~SofaNodeRefGui() override { }

    void buildFrame(FrameNode& frame) const override;
    bool frameChildrenVisible() const override { return getLayout() != FrameNodeLayout::NoLayout; }

    const std::type_info & getOwnerType() override { return typeid(*m_node); }

    const char * getName() const override { return m_node->getName(); }

    core::InternalDataOwner* inspectorOwner() const override { return m_node; }

    bool canToggleAttachment() const override { return true; }
    bool presentationDetached() const override { return m_node && m_node->isDetached(); }
    void setPresentationDetached(bool detached) override {
        if (!m_node) return;
        // Reload can leave the serialized presentation parameter and the
        // live SOFA wrapper out of sync. Update both, including the case where
        // setting the unchanged parameter does not trigger a callback.
        if (p_detached.getValue() != detached) p_detached.setValue(detached);
        if (m_node->isDetached() != detached) {
            m_node->setDetached(detached);
            p_size.setValue({0, 0});
            m_header_size = {0, 0};
        }
    }

    void deleteNode() override {}

    void get_links(std::unordered_set<LinkGui*> & links) override {

        if (auto pc = dynamic_cast<core::ParamsContainer*>(m_node)) {
            for (auto p : pc->getParams()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        if (auto pc = dynamic_cast<core::BaseLinkContainer*>(m_node)) {
            for (auto p : pc->getLinks()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }

            for (auto p : pc->getDataIn()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }

            for (auto p : pc->getDataOut()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        if (auto* tc = dynamic_cast<core::BaseLocalTask*>(m_node)) {
            for (auto p : tc->getOutputSignals()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        if (auto* tc = dynamic_cast<core::TaskContainer*>(m_node)) {
            for (auto p : tc->getTasks()) {
                auto l = NodeEditor::toPinGui(p);
                if (l) l->get_links(links);
            }
        }

        auto &obj = m_node->getSofaObject()->object;
        auto &child = m_node->getSofaObject()->child;

        for (auto c : m_node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if (!data_link) continue;
            data_link->get_links(links);
        }

        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i] == NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;
            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            object->get_links(links);
        }

        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->get_links(links);
        }
    }







    void find_external(sofaplugin::AssistSofaNodeWrapper * node, std::unordered_set<core::BaseConnectable*> & external) {
        for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
            auto assist = sofaplugin::toAssistObject(node->getSofaObject()->object[i].get());
            if (assist == NULL) continue;

            for (auto c : assist->getConnectable()) {
                auto pin = NodeEditor::toPinGui(c);
                if (!pin) continue;
                external.insert(c);
            }
        }

        for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
            auto assist = sofaplugin::toAssistNode(node->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isDetached()) continue;
            find_external(assist,external);
        }
    }





    void resizeAction(BaseNodeViewer * /*fw*/) override {}

public:

    void menuAction(BaseNodeViewer * /*fw*/) override {
        ImGui::Text("%s",getName());

        // The NodeView menu owns the attachment action for the persistent
        // visual GUI. Keeping a second button here could dismiss the popup
        // on a different frame before the generic action is delivered.
        auto parse = NamespaceMapEntries<sofaplugin::SofaEntry>::parse(sofaplugin::SofaEntry::getSofaEntries());
        if (auto entry = draw_menu_tree<sofaplugin::SofaEntry>("Create Sofa Object",parse, "")) {
            entry->create(m_node->getSofaObject());
        }
        if(ImGui::BeginMenu("Create Node")) {
            std::string name;
            if(ImGui::InputTextWithHint("", "Node's name", &name, ImGuiInputTextFlags_EnterReturnsTrue)) {
                if(name.empty())
                    name = "Node";
                m_node->add_node(name.c_str());
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndMenu();
        }


        static char s_filter[256];
        ImGui::InputText("Filter", s_filter, 256);
        auto filter = visual::to_lower(s_filter);

        std::map<std::string, NodePinGui*> sorted_pins;

        if(ImGui::TreeNode("Pins")) {
            for (auto c : m_node->getConnectable()) {
                if (!filter.empty()) {
                    auto match = visual::to_lower(c->getName()).find(filter) != std::string::npos;
                    if (!match) continue;
                }
                auto pin = NodeEditor::toPinGui(c);
                if (!pin) continue;
                auto [_, emplaced] = sorted_pins.try_emplace(c->getName(), pin);
                if(!emplaced)
                    std::cerr << "[menuAction] Pin " << c->getName() << " already exists, not added to pin list.\n";
            }

            for(auto [name, pin] : sorted_pins) {
                ImGui::PushID(pin);
                bool b = pin->isExplicitlyVisible();
                if (ImGui::Checkbox(name.c_str(), &b)) {
                    pin->setVisible(b);
                }

                ImGui::PopID();
            }
            ImGui::TreePop();
        }


    }

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
        if(isExpanded()) shrink();
        else expand();
    }

    void drawTreeMenu(BaseNodeViewer * ) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    std::string getInternalDataName() { return std::string("SofaNodeRef"); }

    ed::NodeId getId() const override { return m_ID; }

    inline SofaObjectRefGui * getGuiObject(sofa::core::objectmodel::BaseObject::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssistObject(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
        return NULL;
    }

    inline SofaNodeRefGui * getGuiNode(sofa::simulation::Node::SPtr obj) const {
        auto sofa_assist = sofaplugin::toAssistNode(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);
        return NULL;
    }

    Iterable<BaseSocket> input_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        std::vector<BaseSocket*> internal_sockets;
        for (auto c : m_node->getConnectable()) {
            auto pin = NodeEditor::toPinGui(c);
            if (!pin) continue;
            for (auto o : pin->input_sockets()) {
                internal_sockets.push_back(o);
            }
        }
        if (!internal_sockets.empty())
            res.addContainer(std::move(internal_sockets));

        return res;
    }

    Iterable<BaseSocket> output_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        std::vector<BaseSocket*> internal_sockets;
        for (auto c : m_node->getConnectable()) {
            auto pin = NodeEditor::toPinGui(c);
            if (!pin) continue;
            for (auto o : pin->output_sockets()) {
                internal_sockets.push_back(o);
            }
        }
        if (!internal_sockets.empty())
            res.addContainer(std::move(internal_sockets));

        return res;
    }

    sofa::simulation::Node * getSofaNode() { return m_node->getSofaObject(); }

    core::BaseNode::SPtr duplicate(BaseNodeViewer * ) override { return NULL; }



    core::ContainerContext * getContext() const override { return m_node->getContainerContext(); }

private:
    friend struct FrameNode;
    sofaplugin::AssistSofaNodeWrapper * m_node;


    class SofaAttachedPlaceHolder : public NodeActionGui, public core::InternalData {
    public:

        SofaAttachedPlaceHolder(SofaNodeRefGui * parent)
        : m_parent(parent)
        , m_ID(this)
        {}

        void dragAction(BaseNodeViewer * /*fw*/, Vec2d ) override {}

        void resizeAction(BaseNodeViewer * /*fw*/) override {}

        void menuAction(BaseNodeViewer * /*fw*/) override {
            if (ImGui::Button(m_parent->presentationDetached() ? "Attach" : "Detach")) {
                m_parent->setPresentationDetached(!m_parent->presentationDetached());
                ImGui::CloseCurrentPopup();
            }
        }

        void doubleClickAction(BaseNodeViewer * /*fw*/) override {
            ed::ClearSelection();
            ed::SelectNode(m_parent->getId());
            ed::NavigateToSelection(false);
        }

        // void showInsight(std::chrono::system_clock::time_point &, void *&) override {

        // }

        void drawTreeMenu(BaseNodeViewer * ) override {
            visual::TreeViewFactory::invoke(m_parent->m_node);
        }



        ed::NodeId getId() const override { return m_ID; }

    private:
        SofaNodeRefGui * m_parent;
        ed::NodeId m_ID;
    };

    SofaAttachedPlaceHolder m_in_tree;
};


}
