#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/type/Vec.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/type/vector.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

typedef sofa::defaulttype::RigidDeriv<3,double> RigidDeriv3d;
typedef sofa::defaulttype::RigidCoord<3,double> RigidCoord3d;

int SofaVectorDouble = core::RegisterObject()
    .add_data<sofa::type::vector<double>>("Assist data for a vector of doubles using SOFA types.")
    .add_data<sofa::type::Vec3>("Assist data for a 3D vector using SOFA types.")
    .add_data<sofa::type::vector<sofa::type::Vec3>>("Assist data for a vector of 3D vectors using SOFA types.")
    .add_data<RigidCoord3d>("Assist data for a rigid 3D coordinate using SOFA types.")
    .add_data<sofa::type::Quatd>("Assist data for a quaternion using SOFA types.")
    .add_data<sofa::type::vector<RigidCoord3d>>("Assist data for a vector of rigid 3D coordinates using SOFA types.")
    .add_data<RigidDeriv3d>("Assist data for a rigid 3D derivative using SOFA types.")
    .add_data<sofa::type::vector<RigidDeriv3d>>("Assist data for a vector of rigid 3D derivatives using SOFA types.")
    .add_data<sofa::type::vector<unsigned>>("Assist data for a vector of unsigned integers using SOFA types.");


}


