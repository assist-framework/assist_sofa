#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/type/Vec.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/type/vector.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

typedef sofa::defaulttype::RigidDeriv<3,double> RigidDeriv3d;
typedef sofa::defaulttype::RigidCoord<3,double> RigidCoord3d;

int SofaVectorDouble = SofaFactory::RegisterClass()
.add_data<sofa::type::vector<double>>()
.add_data<sofa::type::Vec3>()
.add_data<sofa::type::vector<sofa::type::Vec3>>()
.add_data<RigidCoord3d>()
.add_data<sofa::type::Quatd>()
.add_data<sofa::type::vector<RigidCoord3d>>()
.add_data<RigidDeriv3d>()
.add_data<sofa::type::vector<RigidDeriv3d>>()
.add_data<sofa::type::vector<unsigned>>();

}


