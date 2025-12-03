#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/Locale.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::xml {

namespace XML_SofaRoot {

    class LoadedSofaValue : public core::InternalData {
    public:

        LoadedSofaValue(TreeElement * p)
        : m_saved(p) {}

        TreeElement * getLoaded() { return m_saved; }

    private:
        TreeElement * m_saved;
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


    void load_sofa_object(sofa::simulation::Node * root,TreeElement * parent) {
        if (parent->Value() == "RequiredPlugin") return;

        if (parent->Value() == "Node") {
            auto new_node = sofaplugin::AssistNode::SPtr(new sofaplugin::AssistNode());
            sofa::core::objectmodel::BaseObjectDescription desc;
            for (auto it = parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
                desc.setAttribute(it->first,it->second);
            }
            new_node->parse(&desc);

            root->addChild(new_node);

            xml::XMLLoadFactory::invoke(new_node.get(),parent);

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
                if (it->second.size() && it->second[0] == BaseConnectionLoading::linkStr()[0]) {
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
                xml::XMLLoadFactory::invoke(assist,parent);

                //Create Post load for sofa/assist connections
                for (unsigned l=0;l<link_in_sofa.size();l++) {
                    if (auto link = object->findLink(link_in_sofa[l].first))  {
                        parent->getRoot()->add_connection(SofaLinkLoading::SPtr(new SofaLinkLoading(link,link_in_sofa[l].second)));
                    } else if (auto data = object->findData(link_in_sofa[l].first))  {
                        parent->getRoot()->add_connection(SofaDataLoading::SPtr(new SofaDataLoading(object.get(),data,link_in_sofa[l].second)));
                    } else {
                        std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_sofa[l].first << "=\"" << link_in_sofa[l].second << "\"" << std::endl;
                    }
                }

                //Create Post load for sofa/assist connections
                for (unsigned l=0;l<link_in_assist.size();l++) {
                    auto connections=BaseConnectionLoading::splitLinks(link_in_assist[l].second);
                    for (unsigned i=0;i<connections.size();i++) {
                        if (auto data = object->findData(link_in_assist[l].first))  {
                            parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(assist,data,link_in_assist[l].second)));
                        } else {
                            std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_assist[l].first << "=\"" << link_in_assist[l].second << "\"" << std::endl;
                        }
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

    core::BaseConnectable * getAssistConnectable(sofaplugin::SofaRoot * root,const std::string & path) {
        if (auto res = root->getInputLink(path)) return res;
        if (auto res = root->getOutputLink(path)) return res;
        if (auto res = root->getInOutputLink(path)) return res;
        if (auto res = root->getDataListInput(path)) return res;
        if (auto res = root->getDataOut(path)) return res;
        return NULL;
    }

    //core::BaseLocalTask * getTaskObject(sofaplugin::SofaRoot * root,const std::string & name) {
    //    for (unsigned i=0;i<root->getTasks().size();i++) {
    //        core::BaseLocalTask * input = root->getTasks()[i]->asInput()->getFromName(name);
    //        if (input) return input;
    //    }

    //    return NULL;
    //}

    core::BaseConnectable * getSofaConnectable(sofaplugin::SofaRoot * root,const std::string & path,unsigned n) {
        std::string obj_path = std::string("@") + path.substr(0,n);;
        sofa::core::objectmodel::BaseObject * owner;
        if (root->getSofaObject()->findLinkDest(owner,obj_path,NULL)) {
            std::string data = path.substr(n+1);
            return getAssistConnectable(root,data);
        } else {
            std::cerr << "Cannot find object with path " << obj_path << std::endl;
        }
        return NULL;
    }


    core::BaseConnectable * getNamedObject(sofaplugin::SofaRoot * root,const std::string & path) {
        auto n = path.find('.');

        if (n==path.npos) getAssistConnectable(root,path);
        else return getSofaConnectable(root,path,n);

        return NULL;
    }

    bool load(sofaplugin::SofaRoot * root,TreeElement * parent) {
        sofa::core::objectmodel::BaseObjectDescription desc;
        for (auto it=parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
            if (it->first == "namespace") continue;
            if (it->first == "template") continue;

            if (auto p = root->getParam(it->first)) {
                xml::XMLLoadFactory::invoke(p,parent);
            } else if (auto n = getNamedObject(root,it->first)) {
                xml::XMLLoadFactory::invoke(n,parent);
            } /*else if (auto n = getTaskObject(root,it->first)) {
                xml::XMLLoadFactory::invoke(n,parent);
            }*/ else {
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


    bool save_node(sofa::simulation::Node * node,TreeElement * root) {
        for (unsigned i=0;i<node->object.size();i++) {
            sofaplugin::BaseAssistSofaObject * assist = sofaplugin::toAssist(node->object[i]);
            XMLSaveFactory::invoke(assist,root);
        }

        for (unsigned i=0;i<node->child.size();i++) {
            TreeElement * sub_node = root->createChild("Node");

            //restore xml attributes
            if (auto assist = sofa::core::objectmodel::SPtr_dynamic_cast<sofaplugin::AssistNode>(node->child[i])) {
                if (auto loaded = assist->internalData().get<LoadedSofaValue>()) {
                    for (auto it=loaded->getLoaded()->attributes().cbegin();it!=loaded->getLoaded()->attributes().cend();it++) {
                        sub_node->setAttribute(it->first,it->second);
                    }
                }
                XMLSaveFactory::invoke(node->child[i].get(),sub_node);
            } else std::cerr << "CANNOT Save not that is not assist !" << std::endl;
        }

        return true;
    }


    bool save(sofaplugin::SofaRoot * node,TreeElement * root) {
        root->addNewline();
        TreeElement * sofa = root->createChild("SofaRoot");

        for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
            xml::XMLSaveFactory::invoke(*it,sofa);
        }

        if (auto l = dynamic_cast<core::BaseLinkContainer*>(node)) {
            for (auto it=l->getDataListInputs().cbegin();it!=l->getDataListInputs().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getDataOuts().cbegin();it!=l->getDataOuts().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getInOutputLinks().cbegin();it!=l->getInOutputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getInputLinks().cbegin();it!=l->getInputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
            for (auto it=l->getOutputLinks().cbegin();it!=l->getOutputLinks().cbegin();it++) xml::XMLSaveFactory::invoke(*it,root);
        }

        save_node(node->getSofaObject(),sofa);

        root->addNewline();

        return true;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<sofaplugin::SofaRoot>(&load);
        XMLSaveFactory::add<sofaplugin::SofaRoot>(&save);
    }

}

}
