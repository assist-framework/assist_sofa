#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

AssistSofaObjectWrapper * SofaRoot::toAssistObject(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<BaseAssistInSofaObject *>(obj);
    if (res) return res;


    sofaplugin::SofaRoot * root = dynamic_cast<sofaplugin::SofaRoot *>(obj->getContext()->getRootContext());
    auto it = root->m_objects_wrapper.find(obj);
    if (it == root->m_objects_wrapper.cend()) {
        std::shared_ptr<AssistSofaObjectWrapper> res(new SofaObject(obj));
        root->m_objects_wrapper[obj] = res;
        return res.get();
    }
    return it->second.get();

    // auto & slaves = obj->getSlaves();
    // for (auto it=slaves.cbegin();it!=slaves.cend();it++) {
    //     if (auto res = dynamic_cast<BaseAssistSofaWrapper*>((*it).get())) {
    //         return res;
    //     }
    // }

    // SofaObject * new_obj = new SofaObject(obj);
    // obj->addSlave(new_obj);
    // return new_obj;
}

AssistSofaParamsWrapper * SofaRoot::toAssistData(sofa::core::objectmodel::BaseData * data) {
    for (auto it=data->getOutputs().cbegin();it!=data->getOutputs().cend();it++) {
        if (auto res = dynamic_cast<AssistSofaParamsWrapper*>(*it)) {
            return res;
        }
    }

    auto owner = data->getOwner();
    if (!owner) return new AssistSofaParamsWrapper(NULL,data);;

    auto base = owner->toBaseObject();
    if (!base) return new AssistSofaParamsWrapper(NULL,data);;

    auto assist = toAssistObject(base);
    if (!assist) return new AssistSofaParamsWrapper(NULL,data);;

    return new AssistSofaParamsWrapper(assist,data);
}

AssistSofaNodeWrapper * SofaRoot::toAssistNode(sofa::simulation::Node * obj) {
    sofaplugin::SofaRoot * root = dynamic_cast<sofaplugin::SofaRoot *>(obj->getRootContext());
    auto it = root->m_nodes_wrapper.find(obj);
    if (it == root->m_nodes_wrapper.cend()) {
        std::shared_ptr<AssistSofaNodeWrapper> res(new AssistSofaNodeWrapper(obj));
        root->m_nodes_wrapper[obj] = res;
        return res.get();
    }
    return it->second.get();
}

void SofaRoot::onBeginAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
    child->addListener(this);
}

void SofaRoot::onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
    child->removeListener(this);
}

void SofaRoot::onBeginAddObject(Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
    if (BaseAssistInSofaObject * res = dynamic_cast<BaseAssistInSofaObject *>(object)) {
        res->object_added_in_sofa();
    }
}

void SofaRoot::onBeginRemoveObject(Node */*parent*/, sofa::core::objectmodel::BaseObject */*object*/) {

}


int SofaRootClass = assist::core::RegisterObject()
.add_task<SofaRoot>(R"(* The `SofaRoot` component provides a bridge between the Assist framework
                 * and a SOFA simulation root node. It exposes access to the underlying
                 * SOFA scene, synchronizes names and state, and offers control utilities
                 * such as animation, stepping, and visitor execution. This component
                 * serves as the main entry point for integrating and managing SOFA
                 * simulations within an Assist graph.)");


}
