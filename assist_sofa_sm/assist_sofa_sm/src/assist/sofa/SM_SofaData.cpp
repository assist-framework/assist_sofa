#include <assist/sofa/SM_SofaData.h>

namespace assist::shared_memory::SM_SofaData {

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        SharedMemoryFactoryRead::add<sofaplugin::AssistSofaParamsWrapper>(&read_sofa_param_sm);

        add_sofa_vec<sofa::type::vector<sofa::type::Vec3f>,3,float,SHM_TYPE_FLOAT>();
        add_sofa_vec<sofa::type::vector<sofa::type::Vec3d>,3,double,SHM_TYPE_DOUBLE>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Triangle>,3,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Quad>,4,unsigned,SHM_TYPE_UINT32>();
        add_sofa_vec<sofa::type::vector<sofa::topology::Edge>,2,unsigned,SHM_TYPE_UINT32>();

        SharedMemoryFactoryRead::add<sofa::core::objectmodel::BaseData>(&read_sofa_base_data);
    }

}

