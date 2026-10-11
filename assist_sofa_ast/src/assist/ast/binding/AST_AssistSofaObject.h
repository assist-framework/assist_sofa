#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/ast/binding/AST_SofaParamsWrapper.h>
#include <assist/ast/binding/AST_BaseParams.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_BaseAssistSofaWrapper {

    //Capture all unbinded data in the Ast to restore value at save time
    class SofaNodeLoaded : public core::InternalData {
    public:
        SofaNodeLoaded(AstNodeElement * e) {
            m_loaded.clear();
            for (auto a : e->getAttributes()) {
                if (a.first == "template") continue;
                m_loaded[a.first] = a.second->getValue();
            }
        }

        std::unordered_map<std::string,std::string> m_loaded;
    };

    // SOFA's VisualModelImpl::parse() consumes the historical XML color
    // attribute through setColor(). It is not a Data field; the AST bridge
    // must not report it as an unknown attribute after ObjectFactory::createObject.
    // Limit this compatibility to OglModel to avoid accepting typos elsewhere.
    inline bool isLegacyOglColor(sofaplugin::AssistSofaObjectWrapper * object,
                                 const std::string & attribute) {
        return attribute == "color"
            && object->getClassName() == "OglModel"
            && object->getSofa()->findData("material") != nullptr;
    }

    bool load(sofaplugin::AssistSofaObjectWrapper * object,AstElement * elmt) {
        AstNodeElement * parent = elmt->as<AstNodeElement>();
        if (!parent) return false;

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(*it);
            if (wrapper) AstLoadFactory::invoke(wrapper,parent);
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(it->second);
            if (wrapper) AstLoadFactory::invoke(wrapper,parent);
        }

        for (auto data : object->getDataFields()) {
            auto wrapper = sofaplugin::toAssistData(data);
            if (wrapper && !parent->getAttribute(wrapper->getName()))
                wrapper->internalData().get_or_create<AstSaveStatus>(AstSaveStatus::MODE_FORCE_NOSAVE);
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
            auto attr = parent->getAttribute((*it)->getName());
            if (attr) attr->bind(object);
        }

        for (auto it=object->getSofa()->getLinkAliases().cbegin();it!=object->getSofa()->getLinkAliases().cend();it++) {
            auto attr = parent->getAttribute(it->first);
            if (attr) attr->bind(object);
        }

        //Process error for non captured data
        for (auto attr : parent->getAttributes()) {
            if (attr.first == "src") {
                attr.second->bind(object);
            } else if (attr.first == "manager" && object->getClassName() == "MCudaSparseLDLSolver") {
                // Historical solver factory consumes this constructor-only option.
                attr.second->bind(object);
            } else if (isLegacyOglColor(object, attr.first)) {
                // The legacy parser has already applied the RGBA color to material.
                // Preserve the original attribute for an editable AST round trip.
                attr.second->bind(object);
            } else if (!attr.second->getBind() && object->findSofaData(attr.first)) {
                // SOFA parsed this field through a Data alias. Its wrapper uses
                // the canonical name, while SofaNodeLoaded keeps the XML name.
                attr.second->bind(object);
            } else if (! attr.second->getBind()) {
                std::cerr << "[Ast Sofa] " << object->getClassName() << " has no attribute '" << attr.second->getName() << "' cannot load attribute in node " << object->getName() << std::endl;
            }
        }

        parent->bind(object);

        return true;
    }

    bool save(sofaplugin::AssistSofaObjectWrapper * object,AstElement * elmt) {
        AstNodeElement * elm = elmt->as<AstNodeElement>();
        if (!elm) return false;



        for (auto data : object->getDataFields()) {
            auto wrapper = sofaplugin::toAssistData(data);
            if (wrapper) AstSaveFactory::invoke(wrapper,elm);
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

        auto loaded = object->internalData().get<SofaNodeLoaded>();
        if (loaded) {
            for (auto it = loaded->m_loaded.cbegin();it != loaded->m_loaded.cend();it++) {
                if (elm->isExcluded(it->first) || elm->getAttribute(it->first)) continue;
                if (object->getSofa()->findData(it->first) ||
                    (it->first == "manager" && object->getClassName() == "MCudaSparseLDLSolver") ||
                    isLegacyOglColor(object, it->first)) {
                    auto attr = AstAttribute::create(it->first);
                    attr->setValue(it->second);
                    elm->addAttribute(attr);
                    attr->bind(object);
                }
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
