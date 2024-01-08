#include <assist/sofa/widget/SofaParamExporter.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

int sofa_menu = visual::MenuNodeFactory::MenuNodeCreator()
.add_menu<SofaComponentMenu>()
.add_menu<SofaParamExporterMenu>();

}
