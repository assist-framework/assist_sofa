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

        // auto it=parent->attributes().begin();
        // while (it!=parent->attributes().end()) {
        //     if (auto res = object->findData(it->first)) {
        //         if (res->read(it->second)) {
        //             sofaplugin::toAssist(res)->internalData().get_or_create<xml::SaveStatus>()->set_xml(it->second, SaveStatus::MODE_XML_LOADED);
        //         }
        //         it = parent->delAttribute(it);
        //     } /*else if (auto res = object->findLink(it->first)) {
        //         res->read(it->second);
        //         it = parent->delAttribute(it);
        //     } */else {
        //         it++;
        //     }
        // }

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            if (parent->Attribute((*it)->getName())) {
                std::string val = parent->Attribute((*it)->getName());

                if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                    parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(object,*it,val)));
                } else {
                    if ((*it)->read(val)) {
                        sofaplugin::toAssist(*it)->internalData().get_or_create<xml::SaveStatus>()->set_xml(val, SaveStatus::MODE_XML_LOADED);
                    } else {
                        std::cerr << "[XMLLoader] " << (*it)->getName() << " cannot read value " << val << std::endl;
                    }
                }

                parent->delAttribute((*it)->getName());
            }
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            if (parent->Attribute(it->first)) {
                std::string val = parent->Attribute(it->first);
                if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                    parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(object,it->second,val)));
                } else {
                    if (it->second->read(val)) {
                        sofaplugin::toAssist(it->second)->internalData().get_or_create<xml::SaveStatus>()->set_xml(val, SaveStatus::MODE_XML_LOADED);
                    } else {
                        std::cerr << "[XMLLoader] " << it->second->getName() << " cannot read value " << val << std::endl;
                    }
                }

                parent->delAttribute(it->first);
            }
        }

        //                //Create Post load for sofa/assist connections
        //                for (unsigned l=0;l<link_in_sofa.size();l++) {
        //                    if (auto link = object->findLink(link_in_sofa[l].first))  {
        //                        parent->getRoot()->add_connection(SofaLinkLoading::SPtr(new SofaLinkLoading(link,link_in_sofa[l].second)));
        //                    } else if (auto data = object->findData(link_in_sofa[l].first))  {
        //                        parent->getRoot()->add_connection(SofaDataLoading::SPtr(new SofaDataLoading(object.get(),data,link_in_sofa[l].second)));
        //                    } else {
        //                        std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_sofa[l].first << "=\"" << link_in_sofa[l].second << "\"" << std::endl;
        //                    }
        //                }

        //                //Create Post load for sofa/assist connections
        //                for (unsigned l=0;l<link_in_assist.size();l++) {
        //                    auto connections=BaseConnectionLoading::splitLinks(link_in_assist[l].second);
        //                    for (unsigned i=0;i<connections.size();i++) {
        //                        if (auto data = object->findData(link_in_assist[l].first))  {
        //                            parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(assist,data,link_in_assist[l].second)));
        //                        } else {
        //                            std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_assist[l].first << "=\"" << link_in_assist[l].second << "\"" << std::endl;
        //                        }
        //                    }
        //                }


        if (auto pc = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(object)) {
            XML_ParamsContainer::load(pc,parent);
            XML_BaseLinkContainer::load(pc,parent);
            XML_TaskContainer::load(pc,parent);
        }

        for (auto it=parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
            std::cerr << "[XMLLoader] " << object->getClassName() << " has no attribute " << it->first << " cannot load attribute in node " << object->getName() << std::endl;
        }

//        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(object)) {
//        }

//        if (auto tc = dynamic_cast<core::TaskContainer*>(object)) {
//            std::cout << object->getName() << " is task input " << std::endl;
//        }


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

