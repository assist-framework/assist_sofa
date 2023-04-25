#include <assist/sofa/custom_gui/SofaGui.h>
#include <assist/core/visual/custom_gui/CustomGUIFactory.h>

namespace assist::sofaplugin
{
	int SofaGuiInt = visual::CustomGUIFactory::RegisterClass()
			.add<SofaGui>("Context");
};
