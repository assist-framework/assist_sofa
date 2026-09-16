#include <assist/pybinding/SofaPyTypeConversion.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/gpu/cuda/CudaTypes.h>

namespace assist::pylib::binding {

int reg_sofa_vec_advanced = RegisterSofaVecAdvanced()
.add<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>>()
.add<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>>()
;

}
