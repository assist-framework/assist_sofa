#include <assist/sofaplugin/CopyJacobian.h>
#include <sofa/core/ObjectFactory.h>

namespace assist::sofaplugin {

int CopyJacobianClass = sofa::core::RegisterObject("Component to copy the constraint jacobian matrix only when desired")
.add<CopyJacobian<sofa::defaulttype::Rigid3dTypes>>()
.add< CopyJacobian<sofa::defaulttype::Vec3dTypes> >()
;

}

