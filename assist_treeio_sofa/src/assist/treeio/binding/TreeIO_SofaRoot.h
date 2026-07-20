#pragma once

#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/treeio/binding/TreeIO_SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/Locale.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaContext.h>
#include <assist/treeio/binding/TreeIO_Container.h>

namespace assist::treeio {

namespace TreeIO_SofaRoot {

    bool can_link_in_sofa(sofa::core::objectmodel::BaseContext* root, const std::string& key, const std::string& path) {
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
            std::cerr << "ROOT PATH : " << root->getPathName() << std::endl;
            std::cerr << "NO OBJECT : " << objectPath << std::endl;
            return false;
        }

        // S’il y a un champ data à vérifier
        if (data.empty()) return false;

        if (dest->findData(data)) {
                std::cerr << "NO DATA : " << objectPath << " " <<  objectPath << std::endl;
            return true;
        }

        return false;
    }

    void load_tree(sofa::simulation::Node * root,TreeElement * parent);

    void load_sofa_object(sofa::simulation::Node * root,TreeElement * parent) {
        sofa::core::objectmodel::BaseObjectDescription desc_create;
        desc_create.setAttribute("type",parent->Value());
        if (parent->Attribute("template")) desc_create.setAttribute("template",parent->Attribute("template")->get());

//            std::vector<std::pair<std::string,std::string>> link_in_sofa;
//            std::vector<std::pair<std::string,std::string>> link_in_assist;

        for (auto attr : parent->attributes()) {
//                if ((*it)->get().size() && (*it)->get()[0] == BaseConnectionLoading::linkStr()[0]) {
//                    link_in_assist.push_back(std::pair<std::string,std::string>((*it)->Value(),(*it)->get()));
//                } else

            //if we can find the link in sofa we immediately add it there
            if (attr->get().size() && attr->get()[0] == BaseConnectionLoading::linkStr()[0]) continue;
            else desc_create.setAttribute(attr->Value(),attr->get());

//                 if ((*it)->get().size() && (*it)->get()[0] == '@') {
// //                    if (can_link_in_sofa(root,(*it)->Value(),(*it)->get())) {
//                         desc_create.setAttribute((*it)->Value(),(*it)->get());
//                         it = parent->delAttribute(it);
// //                        link_in_sofa.push_back(std::pair<std::string,std::string>((*it)->Value(),(*it)->get()));
// //                    }
//     //                else if (is_link_in_sofa(root->getRootContext(),(*it)->Value(),(*it)->get())) desc_create.setAttribute((*it)->Value(),(*it)->get());
// //                    else link_in_sofa.push_back(std::pair<std::string,std::string>((*it)->Value(),(*it)->get()));
//                 } else it++;
// //                else desc_create.setAttribute((*it)->Value(),(*it)->get());
        }

        //it's important to provide the @links in the desc in the factory since obj->parse in sofa does not work properly
        auto object = sofa::core::ObjectFactory::getInstance()->createObject(root,&desc_create);
        if (object) {
            auto assist = sofaplugin::toAssistObject(object);
            TreeIOLoadFactory::invoke(assist,parent);
            assist->setUserCreated();
        } else {
            std::cerr << "Cannot create object type " << parent->Value() << " : ";
            const auto & attrs = desc_create.getAttributeMap();
            for (auto a = attrs.cbegin();a!=attrs.cend();a++) {
                std::string val = (std::string) a->second;
                std::cerr << a->first << "=" << val << " ";
            }
            std::cerr << std::endl;
            const auto & err = desc_create.getErrors();

            for(unsigned i=0;i<err.size();i++)
                std::cerr << err[i] <<  std::endl;

        }
    }

    void load_sofa_node(sofa::simulation::Node * root,TreeElement * parent) {
        // auto new_node = sofa::core::objectmodel::New<sofa::simulation::Node>();
        auto new_node = sofa::core::objectmodel::New<sofaplugin::AssistSofaNode>();
        sofa::core::objectmodel::BaseObjectDescription desc;
        for (auto attr : parent->attributes()) {
            desc.setAttribute(attr->Value(),attr->get());
        }
        new_node->parse(&desc);

        root->addChild(new_node);

        for (auto it=new_node->getDataFields().cbegin();it!=new_node->getDataFields().cend();it++) {
            if (auto attr = parent->Attribute((*it)->getName())) {
                attr->bind(sofaplugin::toAssistData(*it));
            }
        }

        for (auto it=new_node->getDataAliases().cbegin();it!=new_node->getDataAliases().cend();it++) {
            if (auto attr = parent->Attribute(it->first)) {
                attr->bind(sofaplugin::toAssistData(it->second));
            }
        }

        parent->bind(new_node.get());

        for (auto c : parent->childs()) {
            load_tree(new_node.get(),c);
        }
    }

    void load_tree(sofa::simulation::Node * root,TreeElement * parent) {
        if (parent->Value() == "RequiredPlugin") return;

        if (parent->Value() == "Node") {
            load_sofa_node(root,parent);
        } else {
            load_sofa_object(root,parent);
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
        if(auto res = root->getLink(path)) return res;
        if (auto res = root->findDataIn(path)) return res;
        if (auto res = root->findDataOut(path)) return res;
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
        for (auto attr : parent->attributes()) {
            if (auto p = root->getParam(attr->Value())) {
                TreeIOLoadFactory::invoke(p,parent);
            } else if (auto n = getNamedObject(root,attr->Value())) {
                TreeIOLoadFactory::invoke(n,parent);
            } /*else if (auto n = getTaskObject(root,attr->Value())) {
                TreeIOLoadFactory::invoke(n,parent);
            }*/ else {
                desc.setAttribute(attr->Value(),attr->get());
                //std::cerr << root->getClassName() << " has no attribute " << attr->Value() << ". cannot load attribute in node " << root->getName() << std::endl;
            }
        }
        root->getSofaObject()->parse(&desc);
        parent->bind(root);

        //This set directory set the current dir while loading sofa.
        //At delete it restor the current dir to the previous value
        auto dir = setSofaCurrentDirectory(root);
        std::cout << "[TreeIOLoader] Init Sofa DIR = " << dir.GetCurrentDir() << std::endl;
        for (auto c : parent->childs()) {
            load_tree(root->getSofaObject(),c);
        }

        return true;
    }


    void save_child_nodes(sofa::simulation::Node * node,TreeElement * root) {
        for (unsigned i=0;i<node->object.size();i++) {
            sofaplugin::AssistSofaObjectWrapper * assist = sofaplugin::toAssistObject(node->object[i]);
            if (assist->getClassName() == "RequiredPlugin") continue;
            if (assist->isDynamicCreation()) continue;

            auto sofa = root->addChild(assist->getClassName());
            TreeIOSaveFactory::invoke(assist,sofa);
        }

        for (unsigned i=0;i<node->child.size();i++) {
            auto n = root->addChild("Node");
            n->addAttribute("name",node->child[i]->getName())->bind(node->child[i].get());
            save_child_nodes(node->child[i].get(),n);
            n->bind(node->child[i].get());
        }
    }


    bool save(sofaplugin::SofaRoot * node,TreeElement * root) {
        root->bind(node);

//        root->getParent()->addNewLine();

        TreeIO_ParamsContainer::save(node,root);
        TreeIO_BaseLinkContainer::save(node,root);


        save_child_nodes(node->getSofaObject(),root);

//        root->getParent()->addNewLine();

        return true;
    }

    static core::BaseConnectable* get_connectable_sofa_object(sofa::core::objectmodel::BaseComponent* sofa,const std::string& path) {
        auto wrapper = sofaplugin::toAssistObject(sofa);
        if (!wrapper) return NULL;

        for (auto c : wrapper->getConnectable()) {
            if (path == std::string(c->getName())) return c;
        }

        return NULL;
    }

    static core::BaseConnectable* get_connectable_sofa_node(sofa::simulation::Node* node, const std::string& path) {
        // --- normalisation : enlever les séparateurs initiaux ---
        std::string p = path;
        while (!p.empty() && (p[0] == '/' || p[0] == '.'))
            p.erase(p.begin());

        // --- découpe premier token ---
        size_t pos = std::min(
            p.find('.') == std::string::npos ? p.size() : p.find('.'),
            p.find('/') == std::string::npos ? p.size() : p.find('/')
        );

        std::string token = (pos == p.size()) ? p : p.substr(0, pos);
        std::string rest  = (pos == p.size()) ? "" : p.substr(pos + 1);

        if (rest.empty()) {
            auto assist_node = sofaplugin::toAssistNode(node);
            for (auto c : assist_node->getConnectable()) {
                if (c->getName() == token)
                    return c;
            }
            return NULL;
        }

        auto& obj = node->object;
        for (unsigned i = 0; i < obj.size(); i++) {
            if (!obj[i]) continue;
            if (obj[i]->getClassName() == "RequiredPlugin") continue;

            if (obj[i]->getName() == token) {
                return TreeIOGetConnectableFactory::invoke(obj[i].get(),rest);
            }
        }

        // --- recherche node enfant ---
        auto& child = node->child;
        for (unsigned i = 0; i < child.size(); i++) {
            auto childNode = child[i].get();
            if (!childNode) continue;

            if (childNode->getName() == token) {
                return get_connectable_sofa_node(childNode,rest);
            }
        }

        return NULL;
    }

    static core::BaseConnectable* get_connectable_sofa_root(sofaplugin::SofaRoot* root, const std::string& path) {
        return get_connectable_sofa_node(root, path);
    }

    static core::BaseConnectable* get_connectable_AssistSofaContext(sofaplugin::AssistSofaContext* ctx, const std::string& path) {
        auto n = path.find('.');

        if (n == path.npos) {
            std::string nodeName = path;

            for (auto c : ctx->getLinks()) if (c->getName() == nodeName) return c;
            for (auto d : ctx->getDataIn()) if (d->getName() == nodeName) return d;
            for (auto d : ctx->getDataOut()) if (d->getName() == nodeName) return d;

            for (unsigned i=0;i<ctx->getTasks().size();i++) {
                auto task = ctx->getTasks()[i];
                for (auto p : task->get_inputs()) {
                    if (auto c = dynamic_cast<core::BaseConnectable*>(p)) {
                        if (c->getName() == nodeName) return c;
                    }
                }

                for (auto signal_out : ctx->getOutputSignals()) 
                    if (signal_out->getName() == nodeName) return signal_out;
            }

            std::cerr << ctx->getName() << "\n";
            std::cout << path << "\n";
            std::cerr << "[TreeIOGetConnectableFactory] must access data" << std::endl;
            return NULL;
        } else {
            std::string nodeName = path.substr(0, n);
            std::string restPayload = path.substr(n + 1);


            for (auto node : ctx->object.getValue()) {
                auto assist_node = sofaplugin::toAssistObject(node.get());
                if (assist_node->getName() == nodeName) {
                    return TreeIOGetConnectableFactory::invoke(assist_node, restPayload.c_str());
                }
            }

            for (auto node : ctx->child.getValue()) {
                auto assist_node = sofaplugin::toAssistNode(node.get());
                if (assist_node->getName() == nodeName) {
                    return TreeIOGetConnectableFactory::invoke(assist_node, restPayload.c_str());
                }
            }

            std::cerr << "No node found with name: " << nodeName << std::endl;
            return NULL;
        }
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOLoadFactory::add<sofaplugin::SofaRoot>(&load);
        TreeIOSaveFactory::add<sofaplugin::SofaRoot>(&save);

        TreeIOGetConnectableFactory::add<sofaplugin::SofaRoot>(&get_connectable_sofa_root);
        TreeIOGetConnectableFactory::add<sofa::core::objectmodel::BaseComponent>(&get_connectable_sofa_object);
        TreeIOGetConnectableFactory::add<sofa::simulation::Node>(&get_connectable_sofa_node);
        TreeIOGetConnectableFactory::add<sofaplugin::AssistSofaContext>(&get_connectable_AssistSofaContext);
    }

}

}
