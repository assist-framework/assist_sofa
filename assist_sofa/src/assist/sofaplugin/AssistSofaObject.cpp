#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

core::BaseConnectable * SofaObject::getConnectable(const std::string & name) {
    auto data = findSofaData(name);
    if (data) return toAssistData(data);
    return NULL;
}

Iterable<core::BaseConnectable> AssistSofaObjectWrapper::getSofaConnectable() {
    sofa::type::vector<sofa::core::objectmodel::BaseData*> & data = *((sofa::type::vector<sofa::core::objectmodel::BaseData*> *) &getSofa()->getDataFields());
    return core::makeMultiIterable<core::BaseConnectable>()
                    .addFilter(data,[](sofa::core::objectmodel::BaseData* data) {
                        return sofaplugin::toAssistData(data);
                    });
}

core::BaseConnectable * BaseAssistInSofaObject::getConnectable(const std::string & name) {
    auto data = findSofaData(name);
    if (data) return toAssistData(data);

    for (auto it=getParams().cbegin();it!=getParams().cend();it++) {
        if ((*it)->getName() == name) {
            if (auto c = (*it)->getConnectable())
                return c;
        }
    }
    for (auto it=core::BaseLinkContainer::getLinks().cbegin();it!=core::BaseLinkContainer::getLinks().cend();it++) if ((*it)->getName() == name) return *it;
    for (auto it=getDataOuts().cbegin();it!=getDataOuts().cend();it++) if ((*it)->getName() == name) return *it;

    for (unsigned i=0;i<getTasks().size();i++) {
        auto task = getTasks()[i];
        for (auto it=task->getOutputSignals().begin();it!=task->getOutputSignals().end();++it) if ((*it)->getName() == name) return *it;
    }

    return NULL;
}




}

