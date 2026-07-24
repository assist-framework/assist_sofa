#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/ast/binding/AST_SofaParamsWrapper.h>
#include <assist/ast/binding/AST_SofaRoot.h>
#include <assist/ast/binding/AST_BaseParams.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_BaseAssistSofaWrapper {

    //Capture all unbinded data in the Ast to restore value at save time
    class SofaNodeLoaded : public core::InternalData {
    public:
        SofaNodeLoaded(AstElement * e) {
            m_loaded.clear();
            for (auto a : e->attributes(true)) {
                if (a->Value() == "template") m_loaded["template"] = a->get();
                else if (a->Value() == "src") m_loaded["src"] = a->get();
                else if (! a->getBind()) m_loaded[a->Value()] = a->get();
            }
        }

        std::unordered_map<std::string,std::string> m_loaded;
    };

    bool load(sofaplugin::AssistSofaObjectWrapper * object,AstElement * parent) {
        if (auto attr = parent->Attribute("template")) attr->bind(object);
        if (auto attr = parent->Attribute("src")) attr->bind(object);

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(*it);
            if (wrapper) AstLoadFactory::invoke(wrapper,parent);
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(it->second);
            if (wrapper) AstLoadFactory::invoke(wrapper,parent);
        }

        if (auto pc = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(object)) {
            AST_ParamsContainer::load(pc,parent);
            AST_BaseLinkContainer::load(pc,parent);
            AST_TaskContainer::load(pc,parent);
        }

        //Capture all the data that are not loaded by params/data/tasks/assist-links...
        //If data are captured the Ast value is stored in the SaveStatus internal data
        //It not we store it in the SofaNodeLoaded of the component in order to restore all Ast params
        //This is iomportant since sofa has specific Ast tags that are not data or anything but used in canCreate methods
        object->internalData().get_or_create<SofaNodeLoaded>(parent);

        //Process sofa links AFTER the creation of SofaNodeLoaded structure
        //This enforces that links set from Ast will be restored in saved files !
        for (auto it=object->getSofa()->getLinks().cbegin();it!=object->getSofa()->getLinks().cend();it++) {
            if (auto attr = parent->Attribute((*it)->getName())) attr->bind(object);
        }

        for (auto it=object->getSofa()->getLinkAliases().cbegin();it!=object->getSofa()->getLinkAliases().cend();it++) {
            if (auto attr = parent->Attribute(it->first)) attr->bind(object);
        }

        //Process error for non captured data
        for (auto attr : parent->attributes()) {
            std::cerr << "[AstIOLoader] " << object->getClassName() << " has no attribute " << attr->Value() << " cannot load attribute in node " << object->getName() << std::endl;
        }

        parent->bind(object);

        return true;
    }

    bool save(sofaplugin::AssistSofaObjectWrapper * object,AstElement * elm) {
        auto loaded = object->internalData().get<SofaNodeLoaded>();

        if (loaded && loaded->m_loaded.count("src")) {
            //ignore data that are not in the initial Ast --> everithing should be loaded by @src.
            for (auto data : object->getDataFields()) {
                auto wrapper = sofaplugin::toAssistData(data);
                if (!wrapper) continue;
                if (!wrapper->internalData().get<AstSaveStatus>()) continue;

                AstSaveFactory::invoke(wrapper,elm);
            }
        } else {
            for (auto data : object->getDataFields()) {
                auto wrapper = sofaplugin::toAssistData(data);
                if (wrapper) AstSaveFactory::invoke(wrapper,elm);
            }
        }

        if (auto pc = dynamic_cast<core::ParamsContainer*>(object)) {
            AST_ParamsContainer::save(pc,elm);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(object)) {
            AST_BaseLinkContainer::save(lc,elm);
        }

        if (auto tc = dynamic_cast<core::TaskContainer*>(object)) {
            AST_TaskContainer::save(tc,elm);
        }

        elm->bind(object);

        if (loaded) {
            for (auto it = loaded->m_loaded.cbegin();it != loaded->m_loaded.cend();it++) {
                if (elm->Attribute(it->first)) continue;

                auto attr = elm->addAttribute(it->first,it->second);

                if (it->first == "template") attr->bind(object);
                else if (object->getSofa()->findData(it->first)) attr->bind(object);
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<sofaplugin::AssistSofaObjectWrapper>(&load);
        AstSaveFactory::add<sofaplugin::AssistSofaObjectWrapper>(&save);
    }
}

}

