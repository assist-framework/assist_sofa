#include <assist/sofaplugin/CopyJacobian.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int CopyJacobianClass = SofaFactory::RegisterClass()
.add_task<CopyJacobian<sofa::defaulttype::Rigid3dTypes>>()
.add_task< CopyJacobian<sofa::defaulttype::Vec3dTypes> >()
;

}

