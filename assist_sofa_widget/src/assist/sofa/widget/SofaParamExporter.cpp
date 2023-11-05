#include <assist/sofa/widget/SofaParamExporter.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

int sofa_menu = visual::MenuNodeFactory::add_menu<SofaComponentMenu>();
int sofa_param_menu = visual::MenuNodeFactory::add_menu<SofaParamExporterMenu>();

}
