#include <assist/sofa/SM_SofaData.h>
#include <sofa/gpu/cuda/CudaTypes.h>

namespace assist::shared_memory::SM_SofaData {

    static void initSofaDataPlugin(void) __attribute__((constructor));
    static void initSofaDataPlugin(void) {
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>,3,float,SHM_TYPE_FLOAT>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>,3,double,SHM_TYPE_DOUBLE>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3u>,3,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<SReal>,1,double,SHM_TYPE_DOUBLE>();
    }

}

