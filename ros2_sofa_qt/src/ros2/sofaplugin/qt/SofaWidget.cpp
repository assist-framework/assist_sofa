#include <ros2/sofaplugin/qt/SofaWidget.h>
#include <ros2/flow/qt/DataWidgetFactory.h>

namespace ros2::sofaplugin::qt {

int regSofaWidgets = flow::qt::DataWidgetFactory::RegisterClass()
.add<Data<SofaSimulation::DataSofaSimulation> , SofaTreeWidget >()
.add<Data<gl::DataViewerSofa> , SofaViewWidget >()
//.add<Data<FromSofaData::DataSofa> , DataSofaWidget >()
;

}

