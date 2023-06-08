#include <assist/sofa/task/SofaInternalObject.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

	int SofaInternalObjectClass = core::RegisterObject("SofaInternalObject")
			.add_task<SofaInternalObject>();

}
