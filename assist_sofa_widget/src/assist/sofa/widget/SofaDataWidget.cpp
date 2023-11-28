#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/widget/WidgetFactory.h>


namespace assist::sofaplugin {

int imageWidgets = visual::WidgetFactory::RegisterClass()
.add_widget<std::map<std::string,bool>, SofaVisualParamsWidget >()
.add_widget<sofaplugin::SofaRoot, SofaSimulationWidget >();

}
