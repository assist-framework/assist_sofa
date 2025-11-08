#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/xml/ConnectionLoading.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/xml/SofaRoot.h>

namespace assist::xml {

bool load(sofaplugin::BaseAssistSofaObject * object,TreeElement::SPtr parent) {
    object->internalData().create<LoadedSofaValue>(parent);
    for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
        if (parent->Attribute((*it)->getName())) {
            sofaplugin::toAssist(*it)->internalData().create<core::SaveStatus,core::SaveStatusLoaded>(parent->Attribute((*it)->getName()));
            parent->delAttribute((*it)->getName());
        }
    }

    return true;
}

bool save(sofaplugin::BaseAssistSofaObject * object,TreeElement::SPtr root) {
    if (object->getSofa()->getClassName() == "RequiredPlugin") return true;

    auto loaded = object->internalData().get<LoadedSofaValue>();
    if (loaded == NULL) return false;

    TreeElement::SPtr elm = TreeElement::create(loaded->getLoaded()->Value());
    for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
        elm->setAttribute(it->first,it->second);
    }

    for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
        sofa::core::objectmodel::BaseData* data = *it;

        auto wrapper = sofaplugin::toAssist(data);
        if (!wrapper) continue;

        if (wrapper->getInLinked()) {
            if (data->getParent()) {
                if (elm->Attribute("src")) continue;

                elm->setAttribute(wrapper->getName(),data->getParent()->getLinkPath());
            } else {
                ConnectionLoading::save_input_links(wrapper,elm);
            }
        } else {
            auto save = wrapper->internalData().get<core::SaveStatus>();
            if (!save) continue;
            std::ostringstream ss;
            if (save->save(wrapper,ss)) {
                elm->setAttribute(wrapper->getName(),ss.str());
            }
        }
    }

    for (auto it=object->getParams().cbegin();it!=object->getParams().cend();it++) {
        xml::XMLFactory::save(*it,elm);
    }
#ifdef NOINPUT
    auto it=object->getConnectableIterator();
    while (!it->end()) {
        xml::XMLFactory::save(it->get(),elm);
        it->next();
    }
#endif
    root->insertEndChild(elm);

    return true;
}

}

