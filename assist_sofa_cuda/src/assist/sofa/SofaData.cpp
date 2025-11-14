//#include <assist/sofa/data/FromSofaData.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/gpu/cuda/CudaTypes.h>


namespace assist::sofaplugin {

int SofaCudaVectorVec3f = core::RegisterTemplateObject(R"(* The `CudaTypes` header defines GPU-accelerated vector and rigid body types for SOFA.
     * It provides `CudaVector<T>` for device vectors, specialized 1D/2D/3D/6D vectors,
     * and rigid body types (`CudaRigidTypes<2/3,T>`) with position, orientation, and
     * derivative support. Utility functions include `set`, `get`, `add`, and `interpolate`,
     * along with host read/write accessors and type traits for seamless integration
     * with SOFA's linear algebra and mass components.)")
.add_data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>>()
.add_data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>>();

}

