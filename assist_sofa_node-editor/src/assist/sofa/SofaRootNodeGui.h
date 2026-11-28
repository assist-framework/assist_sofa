#pragma once

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/sofa/SofaNodeRefGui.h>
#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaExternalViewer.h>
#include <assist/visual/Utils.h>
#include <assist/sofa/SofaPinVisibilityMenu.h>

namespace assist::visual {

class SofaRootNodeGui : public ContextNodeGui {
public:

    // Params<bool> p_expanded;
    // Params<bool> d_force_sofa_pins;

    SofaRootNodeGui(sofaplugin::SofaRoot * node)
    : ContextNodeGui(node)
    // , p_expanded(_init(false,"expanded",""))
    // , d_force_sofa_pins(_init(true,"force_sofa_pin","Force display sofa pins when connected"))
    , m_node(node)
    { setLayout(FrameNodeLayout::TreeRoot); }

    // Retain the model accessor expected by AST_SofaRootGui.
    core::BaseNode* getNode() const { return m_node; }
    Vec4f getColor(BaseNodeViewer* view) override;

    void buildFrame(FrameNode& frame) const override;
    bool frameChildrenVisible() const override { return getLayout() != FrameNodeLayout::NoLayout; }

    void menuAction(BaseNodeViewer * fw) override {
        ImGui::Text("%s",m_node->getName());
        ImGui::Separator();

        if (fw && ImGui::BeginMenu("Create Data View")) {
            for (auto* connectable : m_node->getConnectable()) {
                auto* data = dynamic_cast<core::BaseData*>(connectable);
                if (data && ImGui::MenuItem(data->getName()))
                    fw->requestDataView(data);
            }
            ImGui::EndMenu();
        }

        // ActionMenuFactory::draw_as_tree(m_node);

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

        drawSofaPinVisibilityMenu(m_node, filter);
    }

public:

    void get_links(std::unordered_set<LinkGui*> & links) override {
        sofaplugin::SofaRoot * node = m_node;
        if (!node) return;

        sofa::simulation::Node * sofa_root = node->getSofaObject();

        for (auto c : node->getConnectable()) {
            auto data_link = NodeEditor::toPinGui(c);
            if (!data_link) continue;
            data_link->get_links(links);
        }

        auto &obj = sofa_root->object;
        for (unsigned i=0;i<obj.size();i++) {
            if (obj[i]==NULL) continue;
            if (obj[i]->getClassName()=="RequiredPlugin") continue;

            auto object = getGuiObject(obj[i].get());
            if (!object) continue;

            object->get_links(links);
        }

        auto &child = sofa_root->child;
        for (unsigned i=0;i<child.size();i++) {
            if (child[i] == NULL) continue;

            auto node = getGuiNode(child[i].get());
            if (!node) continue;
            node->get_links(links);
        }
    }

    void doubleClickAction(BaseNodeViewer* /*fw*/) override {
        // A SofaRoot is a runnable scene, not another graph page.  Keep its
        // graph folded here and open the optional native SofaGLFW viewer.
        if (!sofaplugin::SofaExternalViewer::open(m_node))
            std::cerr << "[SofaRoot] The external SOFA viewer is not available.\n";
    }

    void drawTreeMenu(BaseNodeViewer * /*fw*/) override {
        visual::TreeViewFactory::invoke(m_node);
    }

    const char * getName() const override{
        return m_node->getName();
    }

    void deleteNode() override {

    }

    core::BaseNode::SPtr duplicate(BaseNodeViewer * ) override { return NULL; }

    SofaObjectRefGui * getGuiObject(sofa::core::objectmodel::BaseObject * obj) const {
        auto sofa_assist = sofaplugin::toAssistObject(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaObjectRefGui>(sofa_assist);
        return NULL;
    }

    SofaNodeRefGui * getGuiNode(sofa::simulation::Node * obj) const {
        auto sofa_assist = sofaplugin::toAssistNode(obj);
        if (sofa_assist) return sofa_assist->internalData().get_or_create<SofaNodeRefGui>(sofa_assist);
        return NULL;
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

    // Public block sockets are the shared ContextNodeGui proxy sockets.
    Iterable<BaseSocket> input_sockets() override {
        return ContextNodeGui::input_sockets();
    }

    Iterable<BaseSocket> output_sockets() override {
        return ContextNodeGui::output_sockets();
    }

    void find_external(sofaplugin::AssistSofaNodeWrapper * node, std::unordered_set<core::BaseConnectable*> & external) {
        for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
            auto assist = sofaplugin::toAssistObject(node->getSofaObject()->object[i].get());
            if (assist == NULL) continue;

            for (auto c : assist->getConnectable()) {
                auto pin = NodeEditor::toPinGui(c);
                if (pin) external.insert(c);
            }
        }

        for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
            auto assist = sofaplugin::toAssistNode(node->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isDetached()) continue;
            find_external(assist,external);
        }
    }

private:
    friend struct FrameNode;
    sofaplugin::SofaRoot * m_node;
    std::set<core::BaseConnectable*> m_export;

};


}
