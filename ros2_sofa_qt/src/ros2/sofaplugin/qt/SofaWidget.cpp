#include <ros2/sofaplugin/qt/SofaWidget.h>
#include <ros2/flow/qt/DataWidgetFactory.h>
#include <ros2/sofaplugin/qt/VisualParamsWidget.h>

namespace ros2::sofaplugin::qt {

int regSofaWidgets = flow::qt::DataWidgetFactory::RegisterClass()
.add<Data<SofaSimulation::DataSofaSimulation> , SofaTreeWidget >()
//.add<Data<FromSofaData::DataSofa> , DataSofaWidget >()
.add<Data<std::map<std::string,bool> > , VisualParamsWidget >()
;

}

