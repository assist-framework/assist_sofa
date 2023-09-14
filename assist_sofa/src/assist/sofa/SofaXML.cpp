#include <assist/sofa/SofaXML.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaXMLClass = core::RegisterObject("SofaXML")
.add_task<SofaXML>();

}

