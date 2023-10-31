#include <assist/sofa/widget/SofaExternalizationWidget.h>
#include <assist/visual/widget/WidgetFactory.h>

namespace assist::sofaplugin {

int sofaExternaleWidgets = visual::WidgetFactory::RegisterClass()
.add_widget<sofaplugin::SofaDataWrapper, SofaExternalizationWidget >();

}
