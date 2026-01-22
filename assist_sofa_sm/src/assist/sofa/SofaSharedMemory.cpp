#include <assist/core/ObjectFactory.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/gpu/cuda/CudaTypes.h>
#include <assist/shared_memory/gsm_master.h>

namespace assist::shared_memory {

    template<class SOFA_VEC,typename REAL,shm_data_type_t SM_REAL>
    static int read_sofa_vector_sm(sofa::core::objectmodel::Data<SOFA_VEC> * data, const char * payload) {
        uint32_t dims[1] = { static_cast<uint32_t>(data->getValue().size()) };
        return GsmMaster::shm_write(payload, SM_REAL, 1, dims, data->getValue().data(), sizeof(REAL), data->getCounter());
    }

    static int read_sofa_param_sm(sofaplugin::SofaParamsWrapper * wrapper, const char * payload) {
        return SharedMemoryFactoryRead::invoke(wrapper->getData(),payload);
    }

    template<class SOFA_VEC,typename REAL,shm_data_type_t SM_REAL>
    inline void add_sofa_vec() {
        using WRAPPER = int (*)(sofa::core::objectmodel::Data<SOFA_VEC>*, const char*);
        SharedMemoryFactoryRead::add<sofa::core::objectmodel::Data<SOFA_VEC>>(static_cast<WRAPPER>(&read_sofa_vector_sm<SOFA_VEC,REAL,SM_REAL>));
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        SharedMemoryFactoryRead::add<sofaplugin::SofaParamsWrapper>(&read_sofa_param_sm);

        add_sofa_vec<sofa::type::vector<sofa::type::Vec3f>,float,SHM_TYPE_FLOAT>();
        add_sofa_vec<sofa::type::vector<sofa::type::Vec3d>,double,SHM_TYPE_DOUBLE>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>,float,SHM_TYPE_FLOAT>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>,double,SHM_TYPE_DOUBLE>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3u>,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Triangle>,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Quad>,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Edge>,unsigned,SHM_TYPE_UINT32>();

        // SharedMemoryFactoryRead::add<sofa::core::objectmodel::Data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3u>>>(&read_sofa_vector_sm<unsigned,SHM_TYPE_UINT32>);
    }

}

