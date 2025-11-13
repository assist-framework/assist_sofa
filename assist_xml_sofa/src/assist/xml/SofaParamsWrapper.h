#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/core/internaldata/SaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::xml {

class AssistSofaConnectionLoading : public BaseConnectionLoading {
public:

    typedef std::shared_ptr<AssistSofaConnectionLoading> SPtr;

    AssistSofaConnectionLoading(sofaplugin::BaseAssistSofaObject * node)
    : m_node(node)
    , m_pin(NULL)
    {}

//    core::BaseConnectable * getConnectable(const std::string & name) {
//        auto res = m_node->getConnectable(name);
//        if (res == NULL) std::cerr << "Cannot find data " << name << " in " << m_node->getName() << std::endl;
//        return res;

//    }

//    bool parse(const std::string & key,const std::string & val) {
//        val_link = val;

//        if (auto data = m_node->findSofaData(key)) {
//            m_pin = sofaplugin::toAssist(data);
//            m_connection_loading = BaseConnectionLoading::createFromLink(val);
//            return m_connection_loading != NULL;
//        }

//        if (auto c = m_node->getConnectable(key)) {
//            m_pin = c;
//            m_connection_loading = BaseConnectionLoading::createFromLink(val);
//            return m_connection_loading != NULL;
//        }

//        std::cerr << "Sofa object " << m_node->getName() << " (" << m_node->getClassName() << ") has no connectable pin named " + key << std::endl;
//        return false;
//    }

    std::string toString() {
        return std::string("Cannot connect Sofa object ") + m_node->getName() + " (" + m_node->getClassName() + ") " + m_pin->getName() + "=" + val_link;
    }

    bool load() {
//        return m_connection_loading->getRoot()->connect_input(m_pin,m_connection_loading.get());
        return false;
    }

private:
   sofaplugin::BaseAssistSofaObject * m_node;
   core::BaseConnectable * m_pin;
//   ConnectionLoadingElement::SPtr m_connection_loading;
   std::string val_link;
};


static BaseConnectionLoading::SPtr create_assist_sofa_connection_loading(sofaplugin::BaseAssistSofaObject * sofa, const std::string & key, const std::string & val) {
    std::cout << "LOADINGLDFKNJSLFJ :: " << key << std::endl;
//    AssistSofaConnectionLoading::SPtr loading(new AssistSofaConnectionLoading(assist));

//    if (loading->parse(link_in_assist[l].first,connections[i])) parent->getRoot()->add_connection(loading);
//    else std::cerr << "Cannot parse connection " << parent->Value() << " : " << link_in_assist[l].first << "=\"" << connections[i] << "\"" << std::endl;

//    AssistConnectionLoading::SPtr l(new AssistConnectionLoading(node,connections[i]));
//    if (l->parse(it->first,connections[i])) parent->getRoot()->add_connection(l);
    return NULL;
}

class SofaLinkLoading : public BaseConnectionLoading {
public:

    typedef std::shared_ptr<SofaLinkLoading> SPtr;

    SofaLinkLoading(sofa::core::objectmodel::BaseLink * link,const std::string & val)
    : m_link(link)
    , m_link_path(val)
    {}

    std::string toString() {
        return m_link->getName() + "=" + m_link_path;
    }

    bool load() {
        if (! m_link->read(m_link_path.c_str())) return false;
        m_link->updateLinks();
        return true;
    }

private:
   sofa::core::objectmodel::BaseLink * m_link;
   std::string m_link_path;
};


class SofaDataLoading : public BaseConnectionLoading {
public:

    typedef std::shared_ptr<SofaDataLoading> SPtr;

    SofaDataLoading(sofa::core::objectmodel::BaseObject * owner,sofa::core::objectmodel::BaseData * data,const std::string & val)
    : m_owner(owner)
    , m_data(data)
    , m_link_path(val)
    {}

    std::string toString() {
        return m_data->getName() + "=" + m_link_path;
    }

    bool load() {
        auto lastDot = m_link_path.find_last_of('.');
        if (lastDot == std::string::npos) return false;

        std::string objectPath = m_link_path.substr(0, lastDot);
        std::string dataPath = m_link_path.substr(lastDot + 1);

        sofa::core::objectmodel::BaseObject* dest = nullptr;
        if (!m_owner->findLinkDest(dest, objectPath.c_str(), nullptr)) {
//            std::cerr << "Cannot find dest object " << objectPath << std::endl;
            return false;
        }

        sofa::core::objectmodel::BaseData * data = dest->findData(dataPath);
        if (data == NULL) {
//            std::cerr << "Cannot find dest data " << dataPath << std::endl;
            return false;
        }

        m_data->setParent(data);
        return true;
    }

private:
   sofa::core::objectmodel::BaseObject * m_owner;
   sofa::core::objectmodel::BaseData * m_data;
   std::string m_link_path;
};

class SofaSRCLoading : public BaseConnectionLoading {
public:

    typedef std::shared_ptr<SofaSRCLoading> SPtr;

    SofaSRCLoading(sofaplugin::BaseAssistSofaObject * node, const std::string & path)
    : m_node(node)
    , m_link_path(path)
    {}

    std::string toString() {
        return std::string(m_node->getName()) + "." + std::string (" SRC:") + m_link_path;
    }

    void add_src_link(sofa::core::objectmodel::BaseData * d) {
        m_to_link.push_back(d);
    }

    bool load() {
        sofa::core::objectmodel::BaseObject * obj = m_node->getSofa();
        sofa::core::objectmodel::BaseObject * dst = NULL;
        if (! obj->findLinkDest(dst,m_link_path,NULL)) {
            std::cerr << "No destination node " << m_link_path << std::endl;
            return false;
        }

        for (unsigned i=0;i<m_to_link.size();i++) {
            auto it = dst->getDataAliases().find(m_to_link[i]->getName());
            if (it == dst->getDataAliases().cend()) continue;

            m_to_link[i]->setParent(it->second);
            m_to_link[i]->update();
//            std::cout << "SRCLINK : " << m_to_link[i]->getName() << " to " << m_link_path << std::endl;
//            std::string path = m_link_path + "." + m_to_link[i]->getName();
//            m_to_link[i]->read(path);
        }

        return true;
    }

private:
   sofaplugin::BaseAssistSofaObject * m_node;
   std::string m_link_path;
   std::vector<sofa::core::objectmodel::BaseData *> m_to_link;
};


//static bool save(sofaplugin::SofaParamsWrapper * c, TreeElement * component) {
//    if (c->getInLinked() != NULL) return ConnectionLoading::save_input_links(c,component);

//    auto save = c->internalData().get<core::SaveStatus>();
//    if (save == NULL) return true;

////    if (save->mode() == 0) component->delAttribute(c->getName());
////    else if (save->mode() == 1) component->setAttribute(c->getName(),c->getValueString());
//    return true;
//}

//static bool load(sofaplugin::SofaParamsWrapper * c, TreeElement * parent) {
//    return ConnectionLoading::connect_input(c,parent);
//}

}
