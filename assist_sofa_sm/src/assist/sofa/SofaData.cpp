#include <assist/core/ObjectFactory.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/gpu/cuda/CudaTypes.h>
#include <assist/shared_memory/gsm_master.h>

namespace assist::shared_memory {

    template<class SOFA_VEC,int N_ELMT,typename REAL,shm_data_type_t SM_REAL>
    static int read_sofa_vector_sm(sofa::core::objectmodel::Data<SOFA_VEC> * data, const char * payload, const int) {
        uint32_t dims[1] = { static_cast<uint32_t>(data->getValue().size() * N_ELMT) };
        return shm_write(payload, SM_REAL, 1, dims, data->getValue().data(), sizeof(REAL), data->getCounter());
    }

    static int read_sofa_param_sm(sofaplugin::AssistSofaParamsWrapper * wrapper, const char * payload, const int) {
        return SharedMemoryFactoryRead::invoke(wrapper->getData(),payload,0);
    }

    template<class SOFA_VEC,int N_ELMT,typename REAL,shm_data_type_t SM_REAL>
    inline void add_sofa_vec() {
        using WRAPPER = int (*)(sofa::core::objectmodel::Data<SOFA_VEC>*, const char*, const int);
        SharedMemoryFactoryRead::add<sofa::core::objectmodel::Data<SOFA_VEC>>(static_cast<WRAPPER>(&read_sofa_vector_sm<SOFA_VEC,N_ELMT,REAL,SM_REAL>));
    }

    static int read_sofa_base_data(sofa::core::objectmodel::BaseData * data, const char * payload, const int&) {
        const void* value_ptr = data->getValueVoidPtr();
        const std::type_info& type = *data->getValueTypeInfo()->type_info();
        int version = data->getCounter();

        if (!value_ptr)
            return -1;

        return SharedMemoryFactoryRead::invoke(const_cast<void*>(value_ptr), type, payload, version);
    }

    // TODO : Copy blocks into the buffer to avoid element by element copy
    // TODO : Specific handler for BTD and RowSparseMatrix
    // WARNING : Very inneficient for big sparse matrix
    // WARNING : The data is copied column first
    static int read_sofa_matrix(sofa::linearalgebra::BaseMatrix* data, const char * payload, const int&){
        uint32_t dims[2] = {static_cast<uint32_t>(data->rowSize()), static_cast<uint32_t>(data->colSize())};
        std::vector<double> buff(data->rowSize() * data->colSize(), 0.0);

        for(uint32_t i=0;i<dims[0];i++){
            for(uint32_t j=0;j<dims[1];j++){
                buff[i*dims[0] + j]= data->element(j,i);
            }
        }
        return shm_write(payload, SHM_TYPE_DOUBLE, 2, dims, static_cast<const void*>(buff.data()), sizeof(double), 1);
    }

    static int read_sofa_base_vec(sofa::linearalgebra::BaseVector* data, const char * payload, const int&){
        uint32_t dims[1] = {static_cast<uint32_t>(data->size())};
        std::vector<double> buff(data->size());
        const void* data_ptr = static_cast<const void*>(data->elements(0, data->size(),buff.data()));
        return shm_write(payload, SHM_TYPE_DOUBLE, 1, dims, data_ptr, sizeof(double), 1);
    }

    static void initSofaDataPlugin(void) __attribute__((constructor));
    static void initSofaDataPlugin(void) {
        SharedMemoryFactoryRead::add<sofaplugin::AssistSofaParamsWrapper>(&read_sofa_param_sm);

        add_sofa_vec<sofa::type::vector<sofa::type::Vec3f>,3,float,SHM_TYPE_FLOAT>();
        add_sofa_vec<sofa::type::vector<sofa::type::Vec3d>,3,double,SHM_TYPE_DOUBLE>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>,3,float,SHM_TYPE_FLOAT>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>,3,double,SHM_TYPE_DOUBLE>();
        add_sofa_vec<sofa::gpu::cuda::CudaVector<sofa::type::Vec3u>,3,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Triangle>,3,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Quad>,4,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Edge>,2,unsigned,SHM_TYPE_UINT32>();

        SharedMemoryFactoryRead::add<sofa::core::objectmodel::BaseData>(&read_sofa_base_data);
    }

}

