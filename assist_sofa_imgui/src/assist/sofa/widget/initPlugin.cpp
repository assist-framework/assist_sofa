#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/visual/custom_gui/CustomGUI/CustomGuiContext.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/visual/Utils.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class MenuSofa : public visual::SubMenuBar {
public:
    typedef std::shared_ptr<MenuSofa> SPtr;

    MenuSofa()
    : visual::SubMenuBar("Sofa"){}

    void draw_menu() override {
        for (unsigned i=0;i<core::Context::getRootContext()->getNodes().size();i++) {
            std::cout << core::Context::getRootContext()->getNodes()[i]->getName() << std::endl;
        }

        auto sofa_root = core::Context::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        std::cout << sofa_root->get().size() << std::endl;

        for (auto it= sofa_root->cbegin();it!=sofa_root->cend();it++) {
            auto root = (*it);
            if (ImGui::BeginMenu(root->getName())) {

                if (root->d_accessor.getValue().isAnimated()) {
                    if (ImGui::MenuItem("Stop")) {
                        root->d_accessor.getValue().stop();
                    }
                } else {
                    if (ImGui::MenuItem("Animate")) {
                        root->d_accessor.getValue().animate(0);
                    }

                    if (ImGui::MenuItem("Step")) {
                        root->d_accessor.getValue().step();
                    }
                }

                ImGui::EndMenu();
            }
        }
    }

};

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
//    auto menu = core::Context::getRootContext()->internalData().get_or_create<visual::MenuBar>();
//    menu->addMenu<MenuSofa>();

    visual::MenuBar::getMenu().addItem(visual::BaseMenuBar::SPtr(new MenuSofa));
}

}
