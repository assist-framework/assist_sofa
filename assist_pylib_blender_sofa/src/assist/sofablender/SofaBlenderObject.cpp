#include <assist/core/ObjectFactory.h>
#include <assist/sofablender/SofaBlenderObject.h>
#include <sofa/gpu/cuda/CudaTypes.h>

namespace assist::blender {

int BlenderSofaClass = core::RegisterObject("Blender")
.add_task<BlenderObject<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>,sofa::type::vector<Vec3u> > >()
.add_task<BlenderObject<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>,sofa::type::vector<Vec3u> > >();


}
