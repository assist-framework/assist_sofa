#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/visual/custom_gui/CustomGUI/CustomGuiContext.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/visual/Utils.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class MenuSofa : public visual::MenuBarItem {
public:
    typedef std::shared_ptr<MenuSofa> SPtr;

    MenuSofa() {}

    void draw_menu(visual::MainWindow * mw){
        if (ImGui::BeginMenu("Sofa")) {

            auto sofa_root = core::Context::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
            for (auto it= sofa_root->cbegin();it!=sofa_root->cend();it++) {
                auto root = (*it);
                if (ImGui::BeginMenu(root->getName().c_str())) {

                    if (assist::core::helper::Scheduler::hasSchedulingData(root.get())) {
                        if (ImGui::MenuItem("Stop")) {
                            root->stop();
                        }
                    } else {
                        if (ImGui::MenuItem("Animate")) {
                            root->animate();
                        }

                        if (ImGui::MenuItem("Step")) {
                            root->step();
                        }
                    }

                    if (ImGui::MenuItem("Edit")) {
                        std::map<std::string,std::string> params;
                        params["filename"] = root->d_filename.getValue();

                        visual::CustomGui::SPtr c_gui = core::Context::getRootContext()->internalData().get_or_create<visual::CustomGui>();
                        auto gui = c_gui->createCustomGUI("GuiTextEditor",params);
//                        if (gui) {
//                            auto curw = visual::MainWindow::getBackend()->getWindow(this);
//                            if (curw)
//                        }
                        auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
                        backend->setWindow(gui,mw);
                    }

                    ImGui::End();
                }
            }

            ImGui::EndMenu();
        }
    }

};

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    auto menu = core::Context::getRootContext()->internalData().get_or_create<visual::MenuBar>();
    menu->addMenu<MenuSofa>();
}

}
