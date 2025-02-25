#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofa/widget/SofaEventWidget.h>

namespace assist::sofaplugin {

int imageWidgets = visual::WidgetFactory::RegisterClass()
.add_widget<std::map<std::string,bool>, SofaVisualParamsWidget >()
//.add_widget<sofaplugin::SofaRoot::SofaRootAccessor, SofaSimulationWidget >()
.add_widget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord> , SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord>, sofa::defaulttype::Vec3dTypes::Coord, double >  >()
.add_widget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> , SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord>, sofa::defaulttype::Rigid3dTypes::Coord, double >  >()
//.add_widget<SofaEventVisitor,SofaEventWidget>()
;

}
