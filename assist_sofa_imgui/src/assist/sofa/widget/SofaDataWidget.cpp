#include <assist/sofa/widget/SofaDataWidget.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofa/widget/SofaEventWidget.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/Utils.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

static void initialize_widget(void) __attribute__((constructor));
static void initialize_widget(void) {
    visual::WidgetFactory::RegisterWidget()
        .add<SofaVisualParamsWidget >()
        //.add<SofaSimulationWidget >()
        .add<visual::VectorDataWidgetTemplate<sofa::type::vector<sofa::defaulttype::Vec3dTypes::Coord>, double, 3>>()
        .add<visual::VectorDataWidgetTemplate<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord>, double, 7>>()
        //.add_widget<SofaEventWidget>()
    ;
}


}
