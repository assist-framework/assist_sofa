#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/core/visual/widget/WidgetFactory.h>

namespace assist::sofaplugin {

int imageWidgets = visual::WidgetFactory::RegisterClass()
.add_widget<std::map<std::string,bool>, SofaVisualParamsWidget >()
.add_widget<sofaplugin::DataSofaSimulation, SofaSimulationWidget >();

}
