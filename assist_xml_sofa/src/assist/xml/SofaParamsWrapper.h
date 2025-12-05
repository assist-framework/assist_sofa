#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/SaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::xml {

class AssistSofaConnectionLoading : public BaseConnectionLoading {
public:

    typedef std::shared_ptr<AssistSofaConnectionLoading> SPtr;

    AssistSofaConnectionLoading(sofaplugin::BaseAssistSofaWrapper * node,sofa::core::objectmodel::BaseData * data,const std::string & val)
    : m_node(node)
    , m_data(data)
    , m_link_path(val)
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

//    std::string toString() {
//        return std::string("Cannot connect Sofa object ") + m_node->getName() + " (" + m_node->getClassName() + ") " + m_pin->getName() + "=" + val_link;
//    }

    bool load() override {
        auto swrapper = sofaplugin::toAssist(m_data);

        auto n = m_link_path.find('.');
        if (n==m_link_path.npos) {
            std::string datanode = m_link_path.substr(1);
            core::BaseDataSignal * node = dynamic_cast<core::BaseDataSignal*>(core::Context::getRootContext()->getData(datanode).lock().get());
            if (node) {
                swrapper->connect(node);
                if (swrapper->isConnected(node)) {
                    return true;
                } else {
                    error << "Cannot connect " << swrapper->getName() << " with " << node->getName() << datanode;
                    return false;
                }
            } else {
                error << "no node found with name " << datanode;
                return false;
            }
        } else {
            std::string name_node_dst = m_link_path.substr(1,n-1);
            std::string name_pin_dst = m_link_path.substr(n+1);
            core::BaseNode * node = core::Context::getRootContext()->getNode(name_node_dst).get();

            if (node) {
                if (auto pin = getData(node,name_pin_dst)) {
                    swrapper->connect(pin);
                    if (swrapper->isConnected(pin)) {
                        return true;
                    } else {
                        error << "Cannot connect " << swrapper->getName() << " with " << node->getName();
                        return false;
                    }
                } else {
                    error << "no pin found with name " << name_pin_dst << " in node " << name_node_dst;
                    return false;
                }
            } else {
                error << "no node found with name " << name_node_dst;
                return false;
            }
        }


        error << m_data->getName() << " not implemented connection to " << m_link_path << std::endl;
//        return m_connection_loading->getRoot()->connect_input(m_pin,m_connection_loading.get());
        return false;
    }

    static core::BaseDataSignal * getData(core::BaseNode * c,const std::string & name) {
        if (core::BaseLinkContainer * link = dynamic_cast<core::BaseLinkContainer *>(c)) {
//            if (auto res = link->getInputLink(name)) return res;
//            if (auto res = link->getOutputLink(name)) return res;
            if (auto res = link->getInOutputLink(name)) return res;
//            if (auto res = link->getOutputSignal(name)) return res;
//            if (auto res = link->getDataListInput(name)) return res;
            if (auto res = link->getDataOut(name)) return res;
        }

        return NULL;
    }

private:
   sofaplugin::BaseAssistSofaWrapper * m_node;
   sofa::core::objectmodel::BaseData * m_data;
   std::string m_link_path;
};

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

    SofaSRCLoading(sofaplugin::BaseAssistSofaWrapper * node, const std::string & path)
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
   sofaplugin::BaseAssistSofaWrapper * m_node;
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
