#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/XML_SofaParamsWrapper.h>
#include <assist/xml/XML_SofaRoot.h>
#include <assist/xml/SaveStatus.h>
#include <assist/xml/XML_BaseParams.h>
#include <assist/xml/XML_Container.h>

namespace assist::xml {

namespace XML_BaseAssistSofaWrapper {

    bool load(sofaplugin::AssistSofaObjectWrapper * object,TreeElement * parent) {
        parent->bind(object);

        object->internalData().create<LoadedSofaValue>(parent);
        if (auto attr = parent->Attribute("template")) attr->bind(object);
        if (auto attr = parent->Attribute("src")) attr->bind(object);

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            if (auto attr = parent->Attribute((*it)->getName())) {
                std::string val = attr->get();
                if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                    parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(object,*it,val)));
                }
                auto wrapper = sofaplugin::toAssistData(*it);
                if (!wrapper) continue;
                wrapper->internalData().get_or_create<xml::SaveStatus>(val);
                attr->bind(wrapper);
            }
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            if (auto attr = parent->Attribute(it->first)) {
                std::string val = attr->get();
                if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                    parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(object,it->second,val)));
                }
                auto wrapper = sofaplugin::toAssistData(it->second);
                if (!wrapper) continue;
                wrapper->internalData().get_or_create<xml::SaveStatus>(val);
                attr->bind(wrapper);
            }
        }

        for (auto it=object->getSofa()->getLinks().cbegin();it!=object->getSofa()->getLinks().cend();it++) {
            if (auto attr = parent->Attribute((*it)->getName())) {
                attr->bind(object);
            }
        }

        for (auto it=object->getSofa()->getLinkAliases().cbegin();it!=object->getSofa()->getLinkAliases().cend();it++) {
            if (auto attr = parent->Attribute(it->first)) attr->bind(object);
        }

        if (auto pc = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(object)) {
            XML_ParamsContainer::load(pc,parent);
            XML_BaseLinkContainer::load(pc,parent);
            XML_TaskContainer::load(pc,parent);
        }

        for (auto attr : parent->attributes()) {
            std::cerr << "[XMLLoader] " << object->getClassName() << " has no attribute " << attr->Value() << " cannot load attribute in node " << object->getName() << std::endl;
        }

        return true;
    }

    bool save(sofaplugin::AssistSofaObjectWrapper * object,TreeElement * elm) {
        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData* data = *it;

            auto wrapper = sofaplugin::toAssistData(data);
            if (!wrapper) continue;

//            if (elm->Attribute(wrapper->getName())) {
//                elm->bind(wrapper);
//                continue;
//            }

            if (wrapper->getLinked()) {
                if (data->getParent()) {
                    elm->writeAttribute(wrapper->getName(),data->getParent()->getLinkPath())->bind(wrapper);
                } else {
                    std::string str_link = BaseConnectionLoading::getToOutputPath(wrapper->getConnectableOwner()->getContainerContext(),wrapper->getLinked());
                    elm->writeAttribute(wrapper->getName(),str_link)->bind(wrapper);
                }
            } else {
                auto save = wrapper->internalData().get<xml::SaveStatus>();
                if (!save) continue;
                std::ostringstream ss;
                if (save->save(wrapper,ss)) {
                    elm->writeAttribute(wrapper->getName(),ss.str())->bind(wrapper);
                }
            }
        }

        if (auto pc = dynamic_cast<core::ParamsContainer*>(object)) {
            XML_ParamsContainer::save(pc,elm);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(object)) {
            XML_BaseLinkContainer::save(lc,elm);
        }

        if (auto tc = dynamic_cast<core::TaskContainer*>(object)) {
            XML_TaskContainer::save(tc,elm);
        }

//        auto loaded = object->internalData().get<LoadedSofaValue>();
//        if (loaded != NULL) {
//            for (auto attr : loaded->getLoaded()->attributes()) {
//                if (elm->Attribute(attr->Value())) continue;

//                elm->writeAttribute(attr->Value(), attr->get())->bind(object); //reload unused xml values
//            }
//        }

        elm->bind(object);

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::AssistSofaObjectWrapper>(&load);
        XMLSaveFactory::add<sofaplugin::AssistSofaObjectWrapper>(&save);
    }
}

}

