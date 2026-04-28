#include <assist/sofaplugin/SofaFactory.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

static std::unordered_map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<AssistSofaObjectWrapper>> s_objects_wrapper;
static std::unordered_map<sofa::core::objectmodel::BaseData *,std::shared_ptr<AssistSofaParamsWrapper>> s_data_wrapper;
static std::unordered_map<sofa::simulation::Node *,std::shared_ptr<AssistSofaNodeWrapper>> s_nodes_wrapper;

SofaEntry::SofaEntry(sofa::core::ObjectFactory::Creator::SPtr creator, const std::string &c, const std::string &t)
: m_sofa_creator(creator)
, m_className(c)
, m_templateName(t){}

void SofaEntry::create(sofa::core::objectmodel::BaseContext * ctx) {
    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",m_className);
    arg.setAttribute("template",m_templateName);
    if (arg.getAttributeMap().find("name") == arg.getAttributeMap().cend()) {
        arg.setAttribute("name", m_className);
    }

//    sofa::core::objectmodel::BaseObject::SPtr obj =
    m_sofa_creator->createInstance(ctx,&arg);
//     // if (obj) {
//     //     ctx->addObject(obj);
//     //     return NULL;
//     // }

//     return NULL;
//     // return SofaFactory::getInstance()->createSofaObject(obj);
}



AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<BaseAssistInSofaObject *>(obj);
    if (res) return res;

    auto it = s_objects_wrapper.find(obj);
    if (it != s_objects_wrapper.cend()) return it->second.get();

    std::shared_ptr<AssistSofaObjectWrapper> sofa_res(new SofaObject(obj));
    s_objects_wrapper[obj] = sofa_res;
    return sofa_res.get();
}

AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data) {
    for (auto it=data->getOutputs().cbegin();it!=data->getOutputs().cend();it++) {
        if (auto res = dynamic_cast<AssistSofaParamsWrapper*>(*it)) {
            return res;
        }
    }

    auto owner = data->getOwner();
    if (!owner) {
        std::cerr << "AssistSofaParamsWrapper::owner is null" << std::endl;
        return NULL;
    }

    if (auto base = dynamic_cast<sofa::core::objectmodel::BaseObject*>(owner)) {
        auto assist = toAssistObject(base);
        if (!assist) {
            std::cerr << "toAssistObject base is null" << std::endl;
            return NULL;
        }

        return new AssistSofaParamsWrapper(assist,data);
    } else if(auto node = dynamic_cast<sofa::simulation::Node*>(owner)) {
        auto assist = toAssistNode(node);
        if (!assist) {
            std::cerr << "toAssistObject node is null" << std::endl;
            return NULL;
        }

        return new AssistSofaParamsWrapper(assist,data);
    }

    std::cerr << "AssistSofaParamsWrapper::base is null : " << core::helper::NameDecoder::decodeFullName(typeid(*owner)) << std::endl;
    return NULL;

}

AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj) {
    if (auto w = dynamic_cast<SofaRoot*>(obj)) return w;
    if (auto w = dynamic_cast<AssistSofaNodeWrapper*>(obj)) return w;

    auto it = s_nodes_wrapper.find(obj);
    if (it == s_nodes_wrapper.cend()) {
        std::shared_ptr<AssistSofaNodeWrapper> res(new AssistSofaNode(obj));
        s_nodes_wrapper[obj] = res;
        return res.get();
    }
    return it->second.get();
}

}
