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
    : visual::SubMenuBar("Sofa"){
        nbSteps = 1;
    }

    void draw_menu() override {

        auto sofa_root = core::Context::getRootContext()
                             ->getFastAccess<sofaplugin::SofaRoot>();

        for (auto it = sofa_root->cbegin(); it != sofa_root->cend(); ++it) {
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

                    // ---- Ligne Step + NbSteps ----
                    ImGui::TextUnformatted("Step");
                    ImGui::SameLine();

                    ImGui::PushItemWidth(60);
                    ImGui::InputInt("##NbSteps", &nbSteps);
                    ImGui::PopItemWidth();

                    if (nbSteps < 1) nbSteps = 1;

                    ImGui::SameLine();

                    if (ImGui::SmallButton("Go")) {
                        for (int i = 0; i < nbSteps; ++i) {
                            root->d_accessor.getValue().step();
                        }
                    }
                }

                ImGui::EndMenu();
            }
        }
    }

private:
    int nbSteps = 1;
};


static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
//    auto menu = core::Context::getRootContext()->internalData().get_or_create<visual::MenuBar>();
//    menu->addMenu<MenuSofa>();

    visual::MenuBar::getMenu().addItem(visual::BaseMenuBar::SPtr(new MenuSofa));
}

}
