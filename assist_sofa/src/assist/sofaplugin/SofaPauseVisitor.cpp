#include <assist/sofaplugin/SofaEventVisitor.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaEventVisitorClass = assist::core::RegisterObject("")
.add_task<SofaEventVisitor>();

}
