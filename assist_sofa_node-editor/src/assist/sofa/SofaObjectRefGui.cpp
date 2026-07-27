#include <assist/sofa/SofaObjectRefGui.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

static NodePinGui * create_sofa_accessor(core::DataOut<sofaplugin::AssistSofaObjectWrapper::accessor> * sofa) {
    auto res = new SofaObjectAccessorGui(sofa);
    res->setVisible(true);
    return res;
}


static int RegisteredObject = PinFactory::add<core::DataOut<sofaplugin::AssistSofaObjectWrapper::accessor>>(&create_sofa_accessor);

}