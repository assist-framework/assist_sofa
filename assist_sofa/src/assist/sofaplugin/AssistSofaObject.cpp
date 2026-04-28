#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

core::BaseConnectableOwner * AssistSofaObjectWrapper::getConnectableOwner() const {
    return toAssistNode(dynamic_cast<sofa::simulation::Node*>(getSofa()->getContext()))->getConnectableOwner();
}

core::BaseConnectable * SofaObject::getConnectable(const std::string & name) {
    auto data = findSofaData(name);
    if (data) return toAssistData(data);
    return NULL;
}

Iterable<core::BaseConnectable> AssistSofaObjectWrapper::getSofaConnectable() const {
    return core::makeMultiIterable<core::BaseConnectable>()
                    .addFilter(getSofa()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                        return sofaplugin::toAssistData(data);
                    });
}

core::BaseConnectable * BaseAssistInSofaObject::getConnectable(const std::string & name) {
    for (auto s : getSofaConnectable()) if (s->getName() == name) return s;
    for (auto p : getConnectableParams()) if (p->getName() == name) return p;
    for (auto l : core::BaseLinkContainer::getLinks()) if (l->getName() == name) return l;
    for (auto d : getDataOuts()) if (d->getName() == name) return d;

    for (unsigned i=0;i<getTasks().size();i++) {
        auto task = getTasks()[i];

        for (auto s : task->get_inputs()) if (s->getName() == name) return dynamic_cast<core::BaseConnectable *>(s);
        for (auto s : task->getOutputSignals()) if (s->getName() == name) return s;
    }

    return NULL;
}




}

