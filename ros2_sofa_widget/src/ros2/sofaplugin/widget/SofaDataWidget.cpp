#include <ros2/sofaplugin/widget/SofaDataWidget.h>
#include <ros2/flow/visual/WidgetFactory.h>

namespace ros2::flow::sofaplugin {

int imageWidgets = visual::WidgetFactory::RegisterClass()
.add<flow::Params<std::map<std::string,bool>>, SofaVisualParamsWidget >()
        ;

}
