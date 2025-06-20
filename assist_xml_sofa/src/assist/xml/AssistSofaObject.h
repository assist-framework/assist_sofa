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
//    object->internalData().create<LoadedSofaValue>(parent); //tell sofa that the component has been loaded from XML ==> need to save
//    for (auto it = parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
//        if (it->first == "type") continue;
//        if (it->first == "template") continue;

//        if (it->first == "src") {
//            SofaSRCLoading::SPtr l(new SofaSRCLoading(object,it->second));

//            for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
//                if ((*it)->getName() == "name") continue;
//                if (parent->Attribute((*it)->getName())) continue;
//                l->add_src_link(*it);
//            }

//            ConnectionLoading::add(l);
//        } else if (it->second.size() && it->second[0] == ConnectionLoading::linkStr()[0]) {
//            auto connections=ConnectionLoading::splitLinks(it->second);
//            for (unsigned i=0;i<connections.size();i++) {
//                AssistSofaConnectionLoading::SPtr l(new AssistSofaConnectionLoading(object));
//                if (l->parse(it->first,connections[i])) ConnectionLoading::add(l);
//            }
//        } else if (auto d = object->findSofaData(it->first)) {
//            d->read(it->second);
//            sofaplugin::toAssist(d)->internalData().create<core::SaveStatus,SofaXMLSaveStatus>("toto");
//        } else if (auto l = object->findSofaLink(it->first)) {
//            ConnectionLoading::add(SofaLinkLoading::SPtr(new SofaLinkLoading(l,it->second)));
////            sofaplugin::toAssist(l)->internalData().create<core::SaveStatus,SofaXMLSaveStatus>();
//        } else if (auto p = object->getParam(it->first).lock()) {
//            p->setValueString(it->second.c_str());
//        } else {
//            std::cerr << "Error " << object->getName() <<  "(" << object->getClassName() << ") has no pin or sofa data or link named " << it->first << std::endl;
//        }
//    }

//    return true;


    object->internalData().create<LoadedSofaValue>(parent);
    for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
        if (parent->Attribute((*it)->getName())) {
            sofaplugin::toAssist(*it)->internalData().create<core::SaveStatus,core::SaveStatusLoaded>(parent->Attribute((*it)->getName()));
            parent->delAttribute((*it)->getName());
        }
    }

    for (auto it=parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
        auto connections=ConnectionLoading::splitLinks(it->second);
        for (unsigned i=0;i<connections.size();i++) {
            AssistSofaConnectionLoading::SPtr l(new AssistSofaConnectionLoading(object));
            if (l->parse(it->first,connections[i])) ConnectionLoading::add(l);
            else std::cerr << "Cannot parse connection " << parent->Value() << " : " << it->first << "=\"" << connections[i] << "\"" << std::endl;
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
                ConnectionLoading::save_input_links(wrapper.get(),elm);
            }
        } else {
            auto save = wrapper->internalData().get<core::SaveStatus>();
            if (!save) continue;
            std::ostringstream ss;
            if (save->save(wrapper.get(),ss)) {
                elm->setAttribute(wrapper->getName(),ss.str());
            }
        }
    }

    for (auto it=object->getParams().cbegin();it!=object->getParams().cend();it++) {
        xml::XMLFactory::save(*it,elm);
    }

    auto it=object->getConnectableIterator();
    while (!it->end()) {
        xml::XMLFactory::save(it->get(),elm);
        it->next();
    }

    root->insertEndChild(elm);

    return true;
}

}

