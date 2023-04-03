#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/core/visual/widget/WidgetFactory.h>

namespace assist::sofaplugin {

int imageWidgets = visual::WidgetFactory::RegisterClass()
.add<core::Params<std::map<std::string,bool>>, SofaVisualParamsWidget >()
.add<core::DataNode<sofaplugin::DataSofaSimulation>, SofaSimulationWidget >()
        ;

}
