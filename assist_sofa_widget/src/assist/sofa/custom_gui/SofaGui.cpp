#include <assist/sofa/custom_gui/SofaGui.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::sofaplugin
{
	int SofaGuiInt = visual::CustomGUIFactory::RegisterClass()
			.add<SofaGui>("Context");
};
