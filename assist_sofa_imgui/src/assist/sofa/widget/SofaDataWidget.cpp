#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofa/widget/SofaEventWidget.h>
#include <assist/visual/VisualFactory.h>

namespace assist::sofaplugin {


static void draw_sofa_as_tab(sofa::core::objectmodel::BaseObject * obj) {
    auto assist_obj = toAssist(obj);
    auto data_widget = assist_obj->internalData().get_or_create<SofaDataWidget>();

    if (ImGui::BeginTabBar(obj->getPathName().c_str())) {
        if (ImGui::BeginTabItem("Data")) {
            for (auto it=obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
                data_widget->draw_sofa(*it);
            }

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Links")) {
            for (auto it=obj->getLinks().cbegin();it!=obj->getLinks().cend();it++) {
                ImGui::Text("%s: %s",(*it)->getName().c_str(),(*it)->getValueString().c_str());
            }

            ImGui::EndTabItem();
        }

        if (obj->countLoggedMessages()) {
            if (ImGui::BeginTabItem("Info")) {
                ImGui::Text("Info :");
                ImGui::Text("%s",obj->getLoggedMessagesAsString().c_str());
                ImGui::EndTabItem();
            }
        }

        ImGui::EndTabBar();
    }
}

int tab_view = visual::TabViewFactory::add<sofa::core::objectmodel::BaseObject>(&draw_sofa_as_tab);


int imageWidgets = visual::WidgetFactory::RegisterClass()
.add_widget<std::map<std::string,bool>, SofaVisualParamsWidget >()
//.add_widget<sofaplugin::SofaRoot::SofaRootAccessor, SofaSimulationWidget >()
.add_widget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord> , SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord>, sofa::defaulttype::Vec3dTypes::Coord, double >  >()
.add_widget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> , SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord>, sofa::defaulttype::Rigid3dTypes::Coord, double >  >()
//.add_widget<SofaEventVisitor,SofaEventWidget>()
;

}
