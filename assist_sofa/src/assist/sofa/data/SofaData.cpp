#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/type/Vec.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/type/vector.h>
#include <sofa/registrationcst/ProjectionTypes.h>
namespace assist::sofaplugin {
typedef sofa::defaulttype::RigidDeriv<3,double> RigidDeriv3d;
typedef sofa::defaulttype::RigidCoord<3,double> RigidCoord3d;

int SofaVectorDouble = core::RegisterObject("SofaVectorDouble")
.add_data<sofa::type::vector<double>>();

int SofaVec3 = core::RegisterObject("SofaVec3")
.add_data<sofa::type::Vec3>();

int SofaVectorVec3 = core::RegisterObject("SofaVectorVec3")
.add_data<sofa::type::vector<sofa::type::Vec3>>();

int SofaRigidCoord3= core::RegisterObject("SofaRigidCoord3")
.add_data<RigidCoord3d>();

int SofaVectorRigidCoord3 = core::RegisterObject("SofaVectorRigidCoord3")
.add_data<sofa::type::vector<RigidCoord3d>>();

int SofaRigidDeriv3= core::RegisterObject("SofaRigidDeriv3")
.add_data<RigidDeriv3d>();

int SofaVectorRigidDeriv3 = core::RegisterObject("SofaVectorRigidDeriv3")
.add_data<sofa::type::vector<RigidDeriv3d>>();

int SofaProjectionMatrixData= core::RegisterObject("SofaProjectionMatrixData")
.add_data<sofa::registrationcst::ProjectionMatrixData>();


}


