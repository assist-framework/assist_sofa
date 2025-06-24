#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/xml/ConnectionLoading.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/Locale.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::xml {

class LoadedSofaValue : public core::InternalData {
public:

    LoadedSofaValue(TreeElement::SPtr p)
    : m_saved(p) {}

    TreeElement::SPtr getLoaded() { return m_saved; }

private:
    TreeElement::SPtr m_saved;
};

bool is_link_in_sofa(sofa::core::objectmodel::BaseContext* root, const std::string& key, const std::string& path) {
    if (key == "src") return true;

    std::string objectPath = path; // contient tout, y compris @
    std::string data;

    // Extraire un éventuel .data à la fin
    auto lastDot = path.find_last_of('.');
    if (lastDot != std::string::npos) {
        std::string maybeData = path.substr(lastDot + 1);
        std::string prefix = path.substr(0, lastDot);

        // On vérifie que le `.` est bien après le dernier `/`
        // (pour éviter de couper dans le path)
        auto lastSlash = path.find_last_of('/');
        if (lastSlash == std::string::npos || lastDot > lastSlash) {
            objectPath = prefix;
            data = maybeData;
        }
    }

    // Chercher l’objet avec le path complet (y compris @ et sous-paths)
    sofa::core::objectmodel::BaseObject* dest = nullptr;

    if (!root->findLinkDest(dest, objectPath.c_str(), nullptr)) {
//        std::cerr << "ROOT PATH : " << root->getPathName() << std::endl;
//        std::cerr << "NO OBJECT : " << objectPath << std::endl;
        return false;
    }

    // S’il y a un champ data à vérifier
    if (!data.empty()) {
        if (!dest->findData(data)) {
//            std::cerr << "NO DATA : " << objectPath << " " <<  objectPath << std::endl;
            return false;
        }
    }

    return true;
}


void load_sofa_object(sofa::simulation::Node * root,TreeElement::SPtr parent) {
    if (parent->Value() == "RequiredPlugin") return;

    if (parent->Value() == "Node") {
        auto new_node = sofaplugin::AssistNode::SPtr(new sofaplugin::AssistNode());
        sofa::core::objectmodel::BaseObjectDescription desc;
        for (auto it = parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
            desc.setAttribute(it->first,it->second);
        }
        new_node->parse(&desc);

        root->addChild(new_node);

        xml::XMLFactory::load(new_node.get(),parent);

        for (auto it=parent->childs().cbegin();it!=parent->childs().cend();it++) {
            load_sofa_object(new_node.get(),*it);
        }
    } else {
        sofa::core::objectmodel::BaseObjectDescription desc_create;
        desc_create.setAttribute("type",parent->Value());
    //    if (parent->Attribute("template")) desc_create.setAttribute("template",parent->Attribute("template"));

        std::vector<std::pair<std::string,std::string>> link_in_sofa;
        std::vector<std::pair<std::string,std::string>> link_in_assist;

        for (auto it = parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
            if (it->second.size() && it->second[0] == ConnectionLoading::linkStr()[0]) {
                link_in_assist.push_back(std::pair<std::string,std::string>(it->first,it->second));
            } else if (it->second.size() && it->second[0] == '@') {
                if (is_link_in_sofa(root,it->first,it->second)) desc_create.setAttribute(it->first,it->second);
//                else if (is_link_in_sofa(root->getRootContext(),it->first,it->second)) desc_create.setAttribute(it->first,it->second);
                else link_in_sofa.push_back(std::pair<std::string,std::string>(it->first,it->second));
            } else desc_create.setAttribute(it->first,it->second);
        }

        //it's important to provide the @links in the desc in the factory since obj->parse in sofa does not work properly
        auto object = sofa::core::ObjectFactory::getInstance()->createObject(root,&desc_create);
        if (object) {
            auto assist = sofaplugin::toAssist(object);
            xml::XMLFactory::load(assist.get(),parent);

            //Create Post load for sofa/assist connections
            for (unsigned l=0;l<link_in_sofa.size();l++) {
                if (auto link = object->findLink(link_in_sofa[l].first))  {
                    ConnectionLoading::add(SofaLinkLoading::SPtr(new SofaLinkLoading(link,link_in_sofa[l].second)));
                } else if (auto data = object->findData(link_in_sofa[l].first))  {
                    ConnectionLoading::add(SofaDataLoading::SPtr(new SofaDataLoading(object.get(),data,link_in_sofa[l].second)));
                } else {
                    std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_sofa[l].first << "=\"" << link_in_sofa[l].second << "\"" << std::endl;
                }
            }

            //Create Post load for sofa/assist connections
            for (unsigned l=0;l<link_in_assist.size();l++) {
                auto connections=ConnectionLoading::splitLinks(link_in_assist[l].second);
                for (unsigned i=0;i<connections.size();i++) {
                    AssistSofaConnectionLoading::SPtr loading(new AssistSofaConnectionLoading(assist.get()));
                    if (loading->parse(link_in_assist[l].first,connections[i])) ConnectionLoading::add(loading);
                    else std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_assist[l].first << "=\"" << connections[i] << "\"" << std::endl;
                }
            }
        } else {
            std::cerr << "Cannot create object type " << parent->Value() << std::endl;
        }
    }
}

sofa::helper::system::SetDirectory setSofaCurrentDirectory(sofaplugin::SofaRoot * root) {
    //        std::cout << "ADD SOFA PATH = " << assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath()) << std::endl;
    sofa::helper::system::DataRepository.addLastPath(assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath()));

    if (root->d_sofa_path.getValue().empty())
        return sofa::helper::system::SetDirectory(core::helper::FileRepository::getScenePath());

    std::string path = assist::core::helper::FileRepository::getFullPath(root->d_sofa_path.getValue());

    if (! assist::core::helper::FileRepository::exists(path)) {
        std::cerr << "Cannot set sofa path to " << root->d_sofa_path.getValue() << std::endl;
        return sofa::helper::system::SetDirectory(core::helper::FileRepository::getScenePath());
    }

    if (assist::core::helper::FileRepository::isDirectory(path)) {
        sofa::helper::system::DataRepository.addLastPath(path+"/");
        return sofa::helper::system::SetDirectory(path+"/");
    } else {
        auto parent = assist::core::helper::FileRepository::getParentDirectory(path);
        sofa::helper::system::DataRepository.addLastPath(parent+"/");
        return sofa::helper::system::SetDirectory(parent+"/");
    }
}

bool load(sofaplugin::SofaRoot * root,TreeElement::SPtr parent) {
    sofa::core::objectmodel::BaseObjectDescription desc;
    for (auto it=parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
        if (it->first == "namespace") continue;
        if (it->first == "template") continue;

        if (auto p = root->getParam(it->first).lock()) {
            xml::XMLFactory::load(p,parent);
        } else if (auto n = root->getConnectable(it->first)) {
            xml::XMLFactory::load(n,parent);
        } else {
            desc.setAttribute(it->first,it->second);
            //std::cerr << root->getClassName() << " has no attribute " << it->first << ". cannot load attribute in node " << root->getName() << std::endl;
        }
    }
    root->getSofaObject()->parse(&desc);

    //This set directory set the current dir while loading sofa.
    //At delete it restor the current dir to the previous value
    auto dir = setSofaCurrentDirectory(root);
    for (auto it=parent->childs().cbegin();it!=parent->childs().cend();it++) {
        load_sofa_object(root->getSofaObject(),*it);
    }

    return false;
}


bool save_node(sofa::simulation::Node * node,TreeElement::SPtr root) {
    for (unsigned i=0;i<node->object.size();i++) {
        auto assist = sofaplugin::toAssist(node->object[i]);
        XMLFactory::save(assist.get(),root);
    }

    for (unsigned i=0;i<node->child.size();i++) {
        TreeElement::SPtr sub_node = TreeElement::create("Node");

        //restore xml attributes
        if (auto assist = sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistNode>(node->child[i])) {
            if (auto loaded = assist->internalData().get<LoadedSofaValue>()) {
                for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
                    sub_node->setAttribute(it->first,it->second);
                }
            }
            XMLFactory::save(node->child[i].get(),sub_node);
            root->insertEndChild(sub_node);
        } else std::cerr << "CANNOT Save not that is not assist !" << std::endl;
    }

    return true;
}


bool save(sofaplugin::SofaRoot * node,TreeElement::SPtr root) {
    root->insertEndChild(NewLineTreeElement::create());
    TreeElement::SPtr sofa = TreeElement::create("SofaRoot");

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        xml::XMLFactory::save(*it,sofa);
    }

    auto it=node->getConnectableIterator();
    while (!it->end()) {
        xml::XMLFactory::save(it->get(),sofa);
        it->next();
    }

    save_node(node->getSofaObject(),sofa);

    root->insertEndChild(sofa);
    root->insertEndChild(NewLineTreeElement::create());

    return true;
}

}
