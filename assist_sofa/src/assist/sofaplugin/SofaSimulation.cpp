#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/sofaplugin/SofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

std::shared_ptr<SofaObject> BaseDataSofaContext::getAssistNode(sofa::core::objectmodel::BaseObject * o) {
    core::Context * ctx = core::Context::getRootContext();
    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
            if (sofa->getSofaObject() == o) return sofa;
        }
    }
    return NULL;
}

std::shared_ptr<SofaNode> BaseDataSofaContext::getAssistNode(sofa::simulation::Node * o) {
    core::Context * ctx = core::Context::getRootContext();
    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaNode::SPtr sofa = std::dynamic_pointer_cast<SofaNode>(*it)) {
            if (sofa->getSofaObject() == o) return sofa;
        }
    }
    return NULL;
}


void BaseDataSofaContext::onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
//    std::cout << "onEndAddChild" << std::endl;
    core::Context * ctx = core::Context::getRootContext();

    if (auto sofa = getAssistNode(child)) {
        sofa->d_sofa_object.addDataInput(getDataContainer());
        sofa->notifyEndEdit();
        return;
    }

    auto obj = SofaFactory::create(core::ClassEntry::SPtr(new SofaEntrySofaNodeFromSofa(child)));
    SofaNode::SPtr assist_sofa = std::dynamic_pointer_cast<SofaNode>(obj);
    if (!assist_sofa)  {
        std::cerr << "Error " << child->getClassName() << " cannot be created in assist " << std::endl;
        return;
    }
    ctx->addNode(assist_sofa);
    assist_sofa->d_sofa_object.addDataInput(getDataContainer());
    assist_sofa->setFromSofa();
    assist_sofa->notifyEndEdit();
}

void BaseDataSofaContext::onEndAddObject(sofa::simulation::Node * /*parent*/, sofa::core::objectmodel::BaseObject * child) {
//    std::cout << "onEndAddObject" << std::endl;

    if (child->getClassName()=="RequiredPlugin") return;

    core::Context * ctx = core::Context::getRootContext();

    if (auto sofa = getAssistNode(child)) {
        sofa->d_sofa_object.addDataInput(getDataContainer());
        sofa->notifyEndEdit();
        return;
    }

    auto obj = SofaFactory::create(core::ClassEntry::SPtr(new SofaEntrySofaObjectFromSofa(child)));
    SofaObject::SPtr assist_sofa = std::dynamic_pointer_cast<SofaObject>(obj);
    if (!assist_sofa) {
        std::cerr << "Error " << child->getClassName() << " cannot be created in assist " << std::endl;
        return;
    }
    ctx->addNode(assist_sofa);
    assist_sofa->d_sofa_object.addDataInput(getDataContainer());
    assist_sofa->setFromSofa();
    assist_sofa->notifyEndEdit();
}

void BaseDataSofaContext::onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
//    std::cout << "onBeginRemoveChild" << std::endl;

    core::Context * ctx = core::Context::getRootContext();

    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaNode::SPtr sofa = std::dynamic_pointer_cast<SofaNode>(*it)) {
            if (sofa->getSofaObject() == child) {
                sofa->d_sofa_object.delDataInput(getDataContainer());
                return;
            }
        }
    }
}

void BaseDataSofaContext::onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
//    std::cout << "onBeginRemoveObject" << std::endl;

    core::Context * ctx = core::Context::getRootContext();

    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
            if (sofa->getSofaObject() == object) {
                sofa->d_sofa_object.delDataInput(getDataContainer());
                return;
            }
        }
    }
}

}
