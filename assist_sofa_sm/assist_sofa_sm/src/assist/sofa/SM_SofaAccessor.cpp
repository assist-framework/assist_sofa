#include <assist/core/ObjectFactory.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/shared_memory/gsm_master.h>

namespace assist::shared_memory {

    PayloadObject getConnectableFromSofaNode(sofa::simulation::Node* node,const char * payload) {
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

        auto& obj = node->object;
        for (unsigned i = 0; i < obj.size(); i++) {
            if (!obj[i]) continue;
            if (obj[i]->getClassName() == "RequiredPlugin") continue;

            if (obj[i]->getName() == token) {
                if (rest.empty()) {
                    sofa::core::objectmodel::BaseComponent* object = obj[i].get();
                    const std::type_info & real_type = typeid(*object);
                    void* cast_ptr = core::helper::AbiCast::abi_dynamic_cast(object,typeid(sofa::core::objectmodel::BaseComponent),real_type);
                    return {cast_ptr,&real_type};
                } else return GetBaseFromPayload::invoke(obj[i].get(),rest.c_str());
            }
        }

        // --- recherche node enfant ---
        auto& child = node->child;
        for (unsigned i = 0; i < child.size(); i++) {
            auto childNode = child[i].get();
            if (!childNode) continue;

            if (childNode->getName() == token) {
                if (rest.empty()) return {child[i].get(),&typeid(child[i].get())};
                else return getConnectableFromSofaNode(childNode,rest.c_str());
            }
        }

        return {NULL,NULL};
    }

    PayloadObject getConnectableFromBaseAssistInSofaObject(assist::sofaplugin::BaseAssistInSofaObject* node,const char * payload){
        std::string name = payload;
        for (auto c : node->getConnectable()) {
            if (std::string(name) == std::string(c->getName())) {
                return {c,&c->getTypeInfo()};
            }
        }
        return {NULL,NULL};
    }

    PayloadObject getConnectableFromSofaRoot(sofaplugin::SofaRoot* node,const char * payload) {
        for (auto c : node->getConnectable()) {
            if (std::string(c->getName()) == std::string(payload) ) {
                return {c,&c->getTypeInfo()};
            }
        }
        return getConnectableFromSofaNode(node, payload);
    }

    static void initSofaAccessorPlugin(void) __attribute__((constructor));
    static void initSofaAccessorPlugin(void) {
        SmCallMethodFactory::RegisterObjectMethod()
        .add<assist::sofaplugin::SofaRoot>("step","perform one step in sofa. It takes on optional argument with is the number of step",[](assist::sofaplugin::SofaRoot* root, SmCallMethodFactory::sm_Args * args,SmCallMethodFactory::sm_Return * /*ret*/){
            int step = 1;
            args->read(step);
            for (int i=0;i<step;i++) root->step();
        });


        // GetBaseFromPayload::add<sofa::simulation::Node>(&getConnectableFromSofaNode);
        GetBaseFromPayload::add<assist::sofaplugin::BaseAssistInSofaObject>(&getConnectableFromBaseAssistInSofaObject);
        GetBaseFromPayload::add<sofaplugin::SofaRoot>(&getConnectableFromSofaRoot);

        // SharedMemoryFactoryRead::add<sofa::core::objectmodel::Data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3u>>>(&read_sofa_vector_sm<unsigned,SHM_TYPE_UINT32>);
    }

}

