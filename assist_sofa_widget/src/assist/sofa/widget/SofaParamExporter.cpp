#include <assist/sofa/widget/SofaParamExporter.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

int sofaparamsWidgets = visual::WidgetFactory::RegisterClass()
.add_widget<sofaplugin::SofaObject::SofaParamExporter, SofaParamsExporterWidget >();

int sofa_menu = visual::MenuNodeFactory::add_menu<SofaComponentMenu>();

}
