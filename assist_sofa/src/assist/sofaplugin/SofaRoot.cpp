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
            .addContainer(getOutputSignals())
            ;
}

bool SofaRoot::isChild(core::BaseConnectableOwner * o) {
    if (o == this) return true;

//    for (unsigned i=0;i<this->object.size();i++) {
//        auto assist = toAssistObject(this->object[i].get());
//        if (assist == NULL) continue;
//        if (assist->isChild(o)) return true;
//    }

//    for (unsigned i=0;i<this->child.size();i++) {
//        auto assist = toAssistNode(this->child[i].get());
//        if (assist == NULL) continue;
//        if (assist->isChild(o)) return true;
//    }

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
        if (!c_child.empty()) res.add(std::move(c_child));
    }

    for (unsigned i=0;i<this->child.size();i++) {
        auto assist = toAssistNode(this->child[i].get());
        if (assist == NULL) continue;
        auto c_child = assist->getConnections();
        if (!c_child.empty()) res.add(std::move(c_child));
    }

    return res;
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
.add<SofaRoot>();


}
