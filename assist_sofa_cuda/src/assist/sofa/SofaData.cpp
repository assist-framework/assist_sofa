//#include <assist/sofa/data/FromSofaData.h>
#include <assist/sofa/data/SofaDataFactory.inl>
#include <assist/core/ObjectFactory.h>

#include <sofa/gpu/cuda/CudaTypes.h>


namespace assist::sofaplugin {

int SofaCudaVectorVec3f = core::RegisterObject("SofaCudaVectorVec3f")
.add_data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>>();

}

