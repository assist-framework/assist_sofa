#pragma once

#include <assist/core/ObjectFactory.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/shared_memory/gsm_master.h>

namespace assist::shared_memory::SM_SofaData {

    template<class SOFA_VEC,int N_ELMT,typename REAL,shm_data_type_t SM_REAL>
    static int read_sofa_vector_sm(sofa::core::objectmodel::Data<SOFA_VEC> * data, const char * payload, const int requested_version) {
        uint32_t dims[1] = { static_cast<uint32_t>(data->getValue().size() * N_ELMT) };
        const int version = requested_version > 0 ? requested_version : (int)data->getCounter();
        return shm_write(payload, SM_REAL, 1, dims, data->getValue().data(), sizeof(REAL), version);
    }

    int read_sofa_param_sm(sofaplugin::AssistSofaParamsWrapper * wrapper, const char * payload, const int requested_version) {
        return SharedMemoryFactoryRead::invoke(wrapper->getData(),payload,requested_version);
    }

    template<class SOFA_VEC,int N_ELMT,typename REAL,shm_data_type_t SM_REAL>
    inline void add_sofa_vec() {
        using WRAPPER = int (*)(sofa::core::objectmodel::Data<SOFA_VEC>*, const char*, const int);
        SharedMemoryFactoryRead::add<sofa::core::objectmodel::Data<SOFA_VEC>>(static_cast<WRAPPER>(&read_sofa_vector_sm<SOFA_VEC,N_ELMT,REAL,SM_REAL>));
    }

    int read_sofa_base_data(sofa::core::objectmodel::BaseData * data, const char * payload, const int& requested_version) {
        const void* value_ptr = data->getValueVoidPtr();
        const std::type_info& type = *data->getValueTypeInfo()->type_info();
        int version = requested_version > 0 ? requested_version : (int)data->getCounter();


        if (!value_ptr)
            return -1;

        return SharedMemoryFactoryRead::invoke(const_cast<void*>(value_ptr), type, payload, version);
    }

    // TODO : Copy blocks into the buffer to avoid element by element copy
    // TODO : Specific handler for BTD and RowSparseMatrix
    // WARNING : Very inneficient for big sparse matrix
    // WARNING : The data is copied column first
    int read_sofa_matrix(sofa::linearalgebra::BaseMatrix* data, const char * payload, const int& requested_version){
        uint32_t dims[2] = {static_cast<uint32_t>(data->rowSize()), static_cast<uint32_t>(data->colSize())};
        std::vector<double> buff(data->rowSize() * data->colSize(), 0.0);

        // Scilab/dense GSM matrices use column-major layout. The previous
        // i*rows+j / element(j,i) indexing was wrong for non-square matrices
        // and could write out of bounds.
        for(uint32_t row=0;row<dims[0];++row){
            for(uint32_t col=0;col<dims[1];++col){
                buff[(size_t)col*dims[0] + row] = data->element(row,col);
            }
        }
        return shm_write(payload, SHM_TYPE_DOUBLE, 2, dims, static_cast<const void*>(buff.data()), sizeof(double), requested_version > 0 ? requested_version : 1);
    }

    int read_sofa_base_vec(sofa::linearalgebra::BaseVector* data, const char * payload, const int& requested_version){
        uint32_t dims[1] = {static_cast<uint32_t>(data->size())};
        std::vector<double> buff(data->size());
        const void* data_ptr = static_cast<const void*>(data->elements(0, data->size(),buff.data()));
        return shm_write(payload, SHM_TYPE_DOUBLE, 1, dims, data_ptr, sizeof(double), requested_version > 0 ? requested_version : 1);
    }

}

