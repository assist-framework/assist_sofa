#pragma once

#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/treeio/SaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::treeio {

namespace TreeIO_AssistSofaParamsWrapper {

    class AssistSofaConnectionLoading : public BaseConnectionLoading {
    public:

        typedef std::shared_ptr<AssistSofaConnectionLoading> SPtr;

        AssistSofaConnectionLoading(sofaplugin::AssistSofaParamsWrapper * data,const std::string & val)
        : m_data(data)
        , m_link_path(val)
        {}

        bool load() override {
            auto swrapper = m_data;

            auto n = m_link_path.find('.');
            if (n==std::string::npos) {
                std::string datanode = m_link_path.substr(1);
                core::BaseDataSignal * node = dynamic_cast<core::BaseDataSignal*>(core::Context::getRootContext()->getData(datanode));
                if (node) {
                    swrapper->connect(node);
                    if (swrapper->isConnected(node)) {
                        return true;
                    } else {
                        error << "Cannot connect sofadata " << swrapper->getName() << " with " << node->getName() << datanode;
                        return false;
                    }
                } else {
                    error << "no node found with name " << datanode;
                    return false;
                }
            } else {
                std::string name_node_dst = m_link_path.substr(1,n-1);
                std::string name_pin_dst = m_link_path.substr(n+1);
                core::BaseNode * node = core::Context::getRootContext()->getNode(name_node_dst);

                if (node) {
                    if (auto pin = dynamic_cast<core::BaseDataSignal*>(TreeIOGetConnectableFactory::invoke(node,name_pin_dst))) {
                        swrapper->connect(pin);
                        if (swrapper->isConnected(pin)) {
                            return true;
                        } else {
                            error << "Cannot connect sofa path " << swrapper->getName() << " with " << node->getName();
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

    private:
       sofaplugin::AssistSofaParamsWrapper * m_data;
       std::string m_link_path;
    };

    std::string save_value(sofaplugin::AssistSofaParamsWrapper * c) {
        if (SaveStatus * s = c->internalData().get<SaveStatus>()) {
            std::ostringstream is;
            if (s->save(c,is)) return is.str();
            else return "";
        } else return "";

        if (c->getNbModification() == 0) return "";

        std::string value = c->getValueString();
        if (value == c->getDefaultValueString()) return "";

        return value;
    }


    static bool save(sofaplugin::AssistSofaParamsWrapper * c, TreeElement * component) {
        std::string link = c->getLinked() ? "" : save_value(c);

        //Export in context
        if (auto node = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
            if (auto p = node->findExportedAsInput(c)) {
                link = std::string("#in:") + p->getName();

                if (auto m = p->getMultiplex()) {
                    if (!link.empty()) link+= ";";
                    link += std::string("}in:") + m->getName();
                }
            }
            if (auto p = node->findExportedAsOutput(c)) {
                if (!link.empty()) link+= ";";
                link = std::string("#out:") + p->getName();

                if (auto m = p->getMultiplex()) {
                    if (!link.empty()) link+= ";";
                    link += std::string("}out:") + m->getName();
                }
            }
        }

        if (c->getLinked()) {
            //Connection in context
            // if (dynamic_cast<sofa::core::objectmodel::BaseData*>(c->getLinked()))
            if (auto w = dynamic_cast<sofaplugin::AssistSofaParamsWrapper*>(c->getLinked())) {
                link += std::string("@") + w->getData()->getPathName();
            } else {
                BaseConnectionLoading::appendPathToOutput(link,c->getConnectableOwner()->getContainerContext(),c->getLinked());
            }
        }

        if (! link.empty())
            component->addAttribute(c->getName(),link)->bind(c);

        return true;
    }

    static bool load(sofaplugin::AssistSofaParamsWrapper * wrapper, TreeElement * parent) {
        if (auto attr = parent->Attribute(wrapper->getName())) {
            std::string val = attr->get();
            if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
                parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(wrapper,val)));
            }
            wrapper->internalData().get_or_create<SaveStatus>(val);
            attr->bind(wrapper);
            return true;
        }

        return false;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOLoadFactory::add<sofaplugin::AssistSofaParamsWrapper>(&load);
        TreeIOSaveFactory::add<sofaplugin::AssistSofaParamsWrapper>(&save);
    }

}

}
