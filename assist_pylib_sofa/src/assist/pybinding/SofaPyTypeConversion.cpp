#include <assist/pybinding/SofaPyTypeConversion.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/defaulttype/RigidTypes.h>

namespace assist::pylib::binding {

int reg_sofa_vec_advanced = RegisterSofaVecAdvanced()
.add<std::vector<sofa::defaulttype::Rigid3dTypes::Coord>>()
.add<std::vector<sofa::defaulttype::Rigid3dTypes::Deriv>>()
.add<std::vector<sofa::type::Vec3>>();

int reg_sofa_type_advanced = RegisterSofaTypeAdvanced()
.add<sofa::defaulttype::Rigid3dTypes::Deriv>()
.add<sofa::defaulttype::Rigid3dTypes::Coord>()
.add<sofa::type::Vec6>()
.add<sofa::type::Vec3>()
.add<sofa::type::Vec3i>();

}
