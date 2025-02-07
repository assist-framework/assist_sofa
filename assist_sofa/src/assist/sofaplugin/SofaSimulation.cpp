#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/sofaplugin/SofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/sofaplugin/SofaObject.h>

namespace assist::sofaplugin {

std::shared_ptr<SofaObject> BaseDataSofaContext::getAssistObject(sofa::core::objectmodel::BaseObject * o) {
    // if (o == NULL) return NULL;
    // if (o->getClassName()=="RequiredPlugin") return NULL;

    // core::Context * ctx = core::Context::getRootContext();
    // for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
    //     if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
    //         if (sofa->getSofaObject() == o) return sofa;
    //     }
    // }

    // auto obj = SofaFactory::getInstance()->createSofaObject(o);
    // SofaObject::SPtr assist_sofa = std::dynamic_pointer_cast<SofaObject>(obj);
    // if (!assist_sofa) {
    //     std::cerr << "Error " << o->getClassName() << " cannot be created in assist " << std::endl;
    //     return NULL;
    // }

    // ctx->addNode(assist_sofa);
    // assist_sofa->setFromSofa();
    // assist_sofa->notifyEndEdit();
    // return assist_sofa;
    return NULL;
}

BaseDataSofaContext * BaseDataSofaContext::getAssistContext(sofa::core::objectmodel::BaseContext * o) {
    return getAssistNode(dynamic_cast<sofa::simulation::Node*>(o));
}

BaseDataSofaContext * BaseDataSofaContext::getAssistContext(sofa::core::objectmodel::BaseNode * o) {
    return getAssistNode(dynamic_cast<sofa::simulation::Node*>(o));
}


BaseDataSofaContext * BaseDataSofaContext::getAssistNode(sofa::simulation::Node * o) {
    // if (o == NULL) return NULL;
    // core::Context * ctx = core::Context::getRootContext();
    // for (auto it=ctx->getGroups().cbegin();it!=ctx->getGroups().cend();it++) {
    //     if (BaseDataSofaContext * sofa = dynamic_cast<BaseDataSofaContext*>((*it).get())) {
    //         if (sofa->getSofaObject() == o) return sofa;
    //     }
    // }

    // auto assist_sofa = SofaFactory::getInstance()->createSofaNode(o);
    // if (!assist_sofa)  {
    //     std::cerr << "Error " << o->getClassName() << " cannot be created in assist " << std::endl;
    //     return NULL;
    // }
    // ctx->addNode(assist_sofa);
    // assist_sofa->setFromSofa();
    // assist_sofa->notifyEndEdit();
    // return assist_sofa.get();
    return NULL;
}




}
