#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/xml/SofaRoot.h>
#include <assist/xml/SaveStatus.h>
#include <assist/xml/core/BaseParams.h>
#include <assist/xml/core/Container.h>

namespace assist::xml {

namespace XML_BaseAssistSofaWrapper {

    bool load(sofaplugin::BaseAssistSofaWrapper * object,TreeElement * parent) {
        object->internalData().create<XML_SofaRoot::LoadedSofaValue>(parent);
        parent->delAttribute("template");
        parent->delAttribute("src");

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            if (parent->Attribute((*it)->getName())) {
                std::string val = parent->Attribute((*it)->getName());
                if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                    parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(object,*it,val)));
                }
                parent->delAttribute((*it)->getName());
            }
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            if (parent->Attribute(it->first)) {
                std::string val = parent->Attribute(it->first);
                if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                    parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(object,it->second,val)));
                }
                parent->delAttribute(it->first);
            }
        }

        for (auto it=object->getSofa()->getLinks().cbegin();it!=object->getSofa()->getLinks().cend();it++) {
            parent->delAttribute((*it)->getName());
        }

        for (auto it=object->getSofa()->getLinkAliases().cbegin();it!=object->getSofa()->getLinkAliases().cend();it++) {
            parent->delAttribute(it->first);
        }

        if (auto pc = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(object)) {
            XML_ParamsContainer::load(pc,parent);
            XML_BaseLinkContainer::load(pc,parent);
            XML_TaskContainer::load(pc,parent);
        }

        for (auto it=parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
            std::cerr << "[XMLLoader] " << object->getClassName() << " has no attribute " << it->first << " cannot load attribute in node " << object->getName() << std::endl;
        }

        return true;
    }

    bool save(sofaplugin::BaseAssistSofaWrapper * object,TreeElement * root) {
        if (object->getSofa()->getClassName() == "RequiredPlugin") return true;

        auto loaded = object->internalData().get<XML_SofaRoot::LoadedSofaValue>();
        if (loaded == NULL) return false;

        TreeElement * elm = root->createChild(loaded->getLoaded()->Value());
        for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
            elm->setAttribute(it->first,it->second);
        }

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData* data = *it;

            auto wrapper = sofaplugin::toAssist(data);
            if (!wrapper) continue;

            if (wrapper->getLinked()) {
                if (data->getParent()) {
                    if (elm->Attribute("src")) continue;

                    elm->setAttribute(wrapper->getName(),data->getParent()->getLinkPath());
                } else {
                    std::string str_link = BaseConnectionLoading::getPath(wrapper->getLinked());
                    root->setAttribute(wrapper->getName(),str_link);
                }
            } else {
                auto save = wrapper->internalData().get<xml::SaveStatus>();
                if (!save) continue;
                std::ostringstream ss;
                if (save->save(wrapper,ss)) {
                    elm->setAttribute(wrapper->getName(),ss.str());
                }
            }
        }

        for (auto it=object->getParams().cbegin();it!=object->getParams().cend();it++) {
            xml::XMLSaveFactory::invoke(*it,elm);
        }

        if (auto l = dynamic_cast<core::BaseLinkContainer*>(object)) {
            for (auto it=l->getDataListInputs().cbegin();it!=l->getDataListInputs().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getDataOuts().cbegin();it!=l->getDataOuts().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getInOutputLinks().cbegin();it!=l->getInOutputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getInputLinks().cbegin();it!=l->getInputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getOutputLinks().cbegin();it!=l->getOutputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            // for (auto it=l->getOutputSignals().cbegin();it!=l->getOutputSignals().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            // for (auto it=l->getTasks().cbegin();it!=l->getTasks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::BaseAssistSofaWrapper>(&load);
        XMLSaveFactory::add<sofaplugin::BaseAssistSofaWrapper>(&save);
    }
}

}

