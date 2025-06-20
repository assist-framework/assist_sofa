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

void load_sofa_object(sofa::simulation::Node * node,TreeElement::SPtr parent) {
    if (parent->Value() == "RequiredPlugin") return;

    if (parent->Value() == "Node") {
        auto new_node = sofaplugin::AssistNode::SPtr(new sofaplugin::AssistNode());
        node->addChild(new_node);

        xml::XMLFactory::load(new_node.get(),parent);
        return;
    }

    sofa::core::objectmodel::BaseObjectDescription desc_create;
    desc_create.setAttribute("type",parent->Value());
//    if (parent->Attribute("template")) desc_create.setAttribute("template",parent->Attribute("template"));
    for (auto it = parent->attributes().cbegin();it!=parent->attributes().cend();it++) {
        if (it->second.size() && it->second[0] == ConnectionLoading::linkStr()[0]) continue;
        desc_create.setAttribute(it->first,it->second);
    }

    //it's important to provide the @links in the desc in the factory since obj->parse in sofa does not work properly
    auto object = sofa::core::ObjectFactory::getInstance()->createObject(node,&desc_create);
    if (object) {
        auto assist = sofaplugin::toAssist(object);
        xml::XMLFactory::load(assist.get(),parent);
    } else {
        std::cerr << "Cannot create object type " << parent->Value() << std::endl;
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
