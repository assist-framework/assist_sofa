#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

Iterable<core::BaseConnectable> SofaRoot::getConnectable() const {
    return core::makeMultiIterable<core::BaseConnectable>()
            .addFilter(this->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); })
            .add(getConnectableParams())
            .addContainer(m_links)
            .addContainer(m_data_out)
            ;
}

bool SofaRoot::isChild(core::BaseConnectableOwner * o) {
    if (o == this) return true;

    for (unsigned i=0;i<this->object.size();i++) {
        auto assist = toAssistObject(this->object[i].get());
        if (assist == NULL) continue;
        if (assist->isChild(o)) return true;
    }

    for (unsigned i=0;i<this->child.size();i++) {
        auto assist = toAssistNode(this->child[i].get());
        if (assist == NULL) continue;
        if (assist->isChild(o)) return true;
    }

    return false;
}

Iterable<core::Connection> SofaRoot::getConnections() const {
    std::vector<core::Connection> connections;
    for (auto c : this->getConnectable()) {
        for (auto c_to : c->connectedTo()) {
            connections.push_back({c,c_to});
        }
    }

    auto res = core::makeMultiIterable<core::Connection>();

    if (!connections.empty())
        res.addContainer(std::move(connections));

    for (unsigned i=0;i<this->object.size();i++) {
        auto assist = toAssistObject(this->object[i].get());
        if (assist == NULL) continue;
        auto c_child = assist->getConnections();
        if (!c_child.empty()) res.add(c_child);
    }

    for (unsigned i=0;i<this->child.size();i++) {
        auto assist = toAssistNode(this->child[i].get());
        if (assist == NULL) continue;
        auto c_child = assist->getConnections();
        if (!c_child.empty()) res.add(c_child);
    }

    return res;
}

AssistSofaObjectWrapper * SofaRoot::toAssistObject(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<BaseAssistInSofaObject *>(obj);
    
    if (res) return res;

    sofaplugin::SofaRoot * root = dynamic_cast<sofaplugin::SofaRoot *>(obj->getContext()->getRootContext());
    if (! root) {
        std::cerr << "Cannot find SofaRoot for object " << obj->getName() << std::endl;
        return NULL;
    }

    auto it = root->m_objects_wrapper.find(obj);
    if (it != root->m_objects_wrapper.cend()) return it->second.get();

    std::shared_ptr<AssistSofaObjectWrapper> sofa_res(new SofaObject(obj));
    root->m_objects_wrapper[obj] = sofa_res;
    return sofa_res.get();
}

AssistSofaParamsWrapper * SofaRoot::toAssistData(sofa::core::objectmodel::BaseData * data) {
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


int SofaRootClass = assist::core::ObjectFactory::RegisterObject()
.add<SofaRoot>(R"(* The `SofaRoot` component provides a bridge between the Assist framework
                 * and a SOFA simulation root node. It exposes access to the underlying
                 * SOFA scene, synchronizes names and state, and offers control utilities
                 * such as animation, stepping, and visitor execution. This component
                 * serves as the main entry point for integrating and managing SOFA
                 * simulations within an Assist graph.)");


}
