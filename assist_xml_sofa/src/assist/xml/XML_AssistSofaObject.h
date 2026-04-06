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

    class SofaNodeLoaded : public core::InternalData {
    public:
        SofaNodeLoaded(TreeElement * e) {
            m_loaded.clear();
            for (auto a : e->attributes(true)) {
                if (a->Value() == "template") m_loaded["template"] = a->get();
                else if (a->Value() == "src") m_loaded["src"] = a->get();
                else if (! a->getBind()) m_loaded[a->Value()] = a->get();
            }
        }

        std::unordered_map<std::string,std::string> m_loaded;
    };

    bool load(sofaplugin::AssistSofaObjectWrapper * object,TreeElement * parent) {
        if (auto attr = parent->Attribute("template")) attr->bind(object);
        if (auto attr = parent->Attribute("src")) attr->bind(object);

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(*it);
            if (wrapper) XMLLoadFactory::invoke(wrapper,parent);
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(it->second);
            if (wrapper) XMLLoadFactory::invoke(wrapper,parent);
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

        object->internalData().get_or_create<SofaNodeLoaded>(parent);
        parent->bind(object);
        return true;
    }

    bool save(sofaplugin::AssistSofaObjectWrapper * object,TreeElement * elm) {
        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData* data = *it;

            auto wrapper = sofaplugin::toAssistData(data);
            if (wrapper) XMLSaveFactory::invoke(wrapper,elm);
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

        elm->bind(object);

        if (auto loaded = object->internalData().get<SofaNodeLoaded>()) {
            for (auto it = loaded->m_loaded.cbegin();it != loaded->m_loaded.cend();it++) {
                if (elm->Attribute(it->first)) continue;
                elm->addAttribute(it->first,it->second);
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::AssistSofaObjectWrapper>(&load);
        XMLSaveFactory::add<sofaplugin::AssistSofaObjectWrapper>(&save);
    }
}

}

