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

    static core::Base * getConnectableFromSofaNode(sofa::simulation::Node* node,const char * payload) {
        // --- normalisation : enlever les séparateurs initiaux ---
        std::string p = payload;
        while (!p.empty() && (p[0] == '/' || p[0] == '.'))
            p.erase(p.begin());

        // --- découpe premier token ---
        size_t pos = std::min(
            p.find('.') == std::string::npos ? p.size() : p.find('.'),
            p.find('/') == std::string::npos ? p.size() : p.find('/')
        );

        std::string token = (pos == p.size()) ? p : p.substr(0, pos);
        std::string rest  = (pos == p.size()) ? "" : p.substr(pos + 1);

        // --- cas terminal : champ local ---
        if (rest.empty()) {
            for (auto it=node->getDataFields().cbegin();it!=node->getDataFields().cend();it++) if ((*it)->getName() == token) return sofaplugin::toAssistData(*it);
            // for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) if ((*it)->getName() == token) return *it;
            // for (auto it=root->getLinks().cbegin();it!=root->getLinks().cend();it++) if ((*it)->getName() == token) return *it;
            // for (auto it=root->getDataOuts().cbegin();it!=root->getDataOuts().cend();it++) if ((*it)->getName() == token) return *it;
        }
        else {
            // --- recherche objet ---
            auto& obj = node->object;
            for (unsigned i = 0; i < obj.size(); i++) {
                if (!obj[i]) continue;
                if (obj[i]->getClassName() == "RequiredPlugin") continue;

                if (obj[i]->getName() == token) {
                    auto object = sofaplugin::toAssistObject(obj[i].get());
                    if (! object) return NULL;
                    return GetBaseFromPayload::invoke(object,rest.c_str());
                }
            }

            // --- recherche node enfant ---
            auto& child = node->child;
            for (unsigned i = 0; i < child.size(); i++) {
                auto childNode = child[i].get();
                if (!childNode) continue;

                if (childNode->getName() == token) {
                    return getConnectableFromSofaNode(childNode,rest.c_str());
                }
            }
        }

        return NULL;
    }

    // core::BaseData* getConnectableFromBaseAssistInSofaObject(assist::sofaplugin::BaseAssistInSofaObject* node,const char * payload){
    //     std::string name = payload;
    //     for (auto c : node->getConnectable()) {
    //         if (name == c->getName()) {
    //             if (auto pin = dynamic_cast<core::BaseDataSignal*>(c)) {
    //                 return pin;
    //             }
    //         }
    //     }
    //     return NULL;
    // }

    // static core::BaseData* getRootAccessorFromSofaRoot(assist::sofaplugin::SofaRoot* node,const char * payload) {
    //     if (payload == "root"){
    //         for (auto c : node->getConnectable()){
    //             if (payload == c->getName())
    //                 return c;
    //         }
    //         return node->d_accessor
    // }

    // static core::Base * getConnectableFromSofaRoot(sofa::simulation::Node* node,const char * payload) {
    //     return getConnectableFromSofaNode(node, payload);
    // }


    // enum class SofaRootCommand {
    //     SOFAROOT_STEP,
    //     SOFAROOT_STOP,
    //     SOFAROOT_ANIMATE,
    //     SOFAROOT_UNKNOWN
    // };

    // SofaRootCommand parseCommand(const std::string& s) {
    //     if (s == "step") {
    //         return SofaRootCommand::SOFAROOT_STEP;
    //     }
    //     if (s == "stop") {
    //         return SofaRootCommand::SOFAROOT_STOP;
    //     }
    //     if (s == "animate") {
    //         return SofaRootCommand::SOFAROOT_ANIMATE;
    //     }
    //     return SofaRootCommand::SOFAROOT_UNKNOWN;
    // }


    // int write_sofa_root(assist::sofaplugin::SofaRoot* data, const char * payload, void* buffer, uint32_t ndims, uint32_t* dims, shm_data_type_t type, size_t elem_size, int version){
    //     std::string received = static_cast<char*>(buffer);
    //     auto n = received.find('.');
    //     std::string cmd_str, args;
    //     if (n==received.npos) {
    //         cmd_str = received;
    //         args = "";
    //     } else {
    //         cmd_str = received.substr(0,n);
    //         args = received.substr(n+1);
    //     }

    //     switch(parseCommand(cmd_str)){
    //         case SofaRootCommand::SOFAROOT_STEP:
    //         {
    //             int nb_step = 1;
    //             if (!args.empty()){
    //                 auto [ptr, ec] = std::from_chars(args.data(), args.data() + args.size(), nb_step);
    //                 if (ec != std::errc() || ptr != args.data() + args.size()) nb_step = 1;
    //                 if (nb_step < 1) nb_step = 1;
    //             }
    //             for (int i = 0; i < nb_step; ++i) {
    //                 data->d_accessor.getValue().step();
    //             }
    //             // data->step();
    //             break;
    //         }
    //         case SofaRootCommand::SOFAROOT_STOP:
    //         {
    //             data->d_accessor.getValue().stop();
    //             break;
    //         }
    //         case SofaRootCommand::SOFAROOT_ANIMATE:
    //         {
    //             data->d_accessor.getValue().animate(0);
    //             break;
    //         }
    //         case SofaRootCommand::SOFAROOT_UNKNOWN:
    //         {
    //             msg_warning("Unknown command sent through Shared Memory to SofaRoot");
    //             return -1;
    //         }
    //     }

    //     return 1;
    // }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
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

        // SharedMemoryFactoryWrite::add<assist::sofaplugin::SofaRoot>(&write_sofa_root);

        // GetBaseFromPayload::add<sofa::simulation::Node>(&getConnectableFromSofaNode);
        // GetBaseFromPayload::add<sofaplugin::SofaRoot>(&getConnectableFromSofaRoot);
        // GetBaseFromPayload::add<assist::sofaplugin::BaseAssistInSofaObject>(&getConnectableFromBaseAssistInSofaObject);

        // SharedMemoryFactoryRead::add<sofa::core::objectmodel::Data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3u>>>(&read_sofa_vector_sm<unsigned,SHM_TYPE_UINT32>);
    }

}

