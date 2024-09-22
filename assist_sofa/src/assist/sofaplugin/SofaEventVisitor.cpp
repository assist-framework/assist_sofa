#include <assist/sofaplugin/SofaPauseVisitor.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

int SofaPauseVisitorClass = assist::core::RegisterObject("")
.add_task<SofaPauseVisitor>();

}
