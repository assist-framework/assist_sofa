#include <assist/sofa/MouseForceField.h>
#include <sofa/core/ObjectFactory.h>

namespace assist::sofaplugin {

int MouseForceFieldClass = sofa::core::RegisterObject("Direct linear solver based on Sparse LDL^T factorization, implemented with the CSPARSE library")
.add<MouseForceField >()
;

}
