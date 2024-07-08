#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/widget/WidgetFactory.h>


namespace assist::sofaplugin {

int imageWidgets = visual::WidgetFactory::RegisterClass()
.add_data_widget<std::map<std::string,bool>, SofaVisualParamsWidget >()
.add_data_widget<sofaplugin::SofaRoot, SofaSimulationWidget >()
.add_data_widget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord> , SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord>, sofa::defaulttype::Vec3dTypes::Coord, double >  >()
.add_data_widget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> , SofaVecDataTypeWidget<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord>, sofa::defaulttype::Rigid3dTypes::Coord, double >  >()
;

}
