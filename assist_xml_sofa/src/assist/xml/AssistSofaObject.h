#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/xml/SofaRoot.h>
#include <assist/xml/SaveStatus.h>

namespace assist::xml {

namespace XML_BaseAssistSofaObject {

    // bool load(sofaplugin::BaseAssistSofaObject * object,TreeElement * parent) {
    //     object->internalData().create<LoadedSofaValue>(parent);
    //     for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
    //         if (parent->Attribute((*it)->getName())) {
    //             sofaplugin::toAssist(*it)->internalData().create<xml::SaveStatus,core::SaveStatusLoaded>(parent->Attribute((*it)->getName()));
    //             parent->delAttribute((*it)->getName());
    //         }
    //     }

    //     return true;
    // }

    // bool save(sofaplugin::BaseAssistSofaObject * object,TreeElement * root) {
    //     if (object->getSofa()->getClassName() == "RequiredPlugin") return true;

    //     auto loaded = object->internalData().get<LoadedSofaValue>();
    //     if (loaded == NULL) return false;

    //     TreeElement * elm = root->createChild(loaded->getLoaded()->Value());
    //     for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
    //         elm->setAttribute(it->first,it->second);
    //     }

    //     for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
    //         sofa::core::objectmodel::BaseData* data = *it;

    //         auto wrapper = sofaplugin::toAssist(data);
    //         if (!wrapper) continue;

    //         if (wrapper->getInLinked()) {
    //             if (data->getParent()) {
    //                 if (elm->Attribute("src")) continue;

    //                 elm->setAttribute(wrapper->getName(),data->getParent()->getLinkPath());
    //             } else {
    //                 std::string str_link = BaseConnectionLoading::getPath(wrapper->getInLinked());
    //                 root->setAttribute(wrapper->getName(),str_link);
    //             }
    //         } else {
    //             auto save = wrapper->internalData().get<core::SaveStatus>();
    //             if (!save) continue;
    //             std::ostringstream ss;
    //             if (save->save(wrapper,ss)) {
    //                 elm->setAttribute(wrapper->getName(),ss.str());
    //             }
    //         }
    //     }

    //     for (auto it=object->getParams().cbegin();it!=object->getParams().cend();it++) {
    //         xml::XMLSaveFactory::invoke(*it,elm);
    //     }

    //     if (auto l = dynamic_cast<core::BaseLinkContainer*>(object)) {
    //         for (auto it=l->getDataListInputs().cbegin();it!=l->getDataListInputs().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //         for (auto it=l->getDataOuts().cbegin();it!=l->getDataOuts().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //         for (auto it=l->getInOutputLinks().cbegin();it!=l->getInOutputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //         for (auto it=l->getInputLinks().cbegin();it!=l->getInputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //         for (auto it=l->getOutputLinks().cbegin();it!=l->getOutputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //         for (auto it=l->getOutputSignals().cbegin();it!=l->getOutputSignals().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //         for (auto it=l->getTasks().cbegin();it!=l->getTasks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
    //     }

    //     return true;
    // }

    // static void initPlugin(void) __attribute__((constructor));
    // static void initPlugin(void) {
    //     XMLLoadFactory::add<>(&load);
    //     XMLSaveFactory::add<>(&save);
    // }
}

}

