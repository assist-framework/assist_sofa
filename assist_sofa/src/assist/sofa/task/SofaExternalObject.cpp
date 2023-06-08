#include <assist/sofa/task/SofaExternalObject.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

	int SofaExternalObjectClass = core::RegisterObject("SofaExternalObject")
			.add_task<SofaExternalObject>();

}
