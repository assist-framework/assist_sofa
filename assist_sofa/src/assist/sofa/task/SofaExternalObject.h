#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/vector.h>
#include <sofa/simulation/common/xml/XML.h>
#include <sofa/simulation/common/xml/BaseElement.h>
#include <sofa/helper/system/PluginManager.h>

#include <assist/sofa/task/BaseSofaObject.h>

namespace assist::sofaplugin
{

class SofaExternalObject : public BaseSofaObject
{
public:


    Params<std::string> p_sofaXMLDefinition;
    Params<std::string> p_insertionPath;
    Params<std::vector<std::string> > p_requiredPlugins;
    core::DataLinkInOut<DataSofaSimulation> d_simulation;

    SofaExternalObject()
    : p_sofaXMLDefinition(initParams(&p_sofaXMLDefinition,"sofaXMLDefinition","template of sofa object to create"))
    , p_insertionPath(initParams(&p_insertionPath,"insertionPath","path in the root node to insert the sofa object"))
    , p_requiredPlugins(initParams(&p_requiredPlugins,"requiredPlugins","path in the root node to insert the sofa object"))
    , d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , m_realObject(NULL)
    {
        m_isDirty = false;

        p_requiredPlugins.addCallback([this]()
        {
            auto& pluginManager = sofa::helper::system::PluginManager::getInstance();
            for(std::string plug : p_requiredPlugins.getValue())
            {
                pluginManager.loadPlugin(plug);
            }

            if(m_isDirty)
                m_isDirty = (!objectCreation() || !updateInputs() || !updateOutputs());
        });

        p_sofaXMLDefinition.addCallback([this](){ m_isDirty = true;
                                                  m_isDirty = (!objectCreation() || !updateInputs() || !updateOutputs());});


        p_insertionPath.addCallback([this]()
        {
            if(p_insertionPath.getValue().empty())
                return;
            removeFromGraph();
            addToGraph();
            m_oldPath = p_insertionPath.getValue();
        });

        installTask("connection", [this](core::TaskEvent *)
        {
            m_isDirty = true;
            m_isDirty = !addToGraph();
        })
        .addInputs(core::TaskInput_OnConnection::create({&d_simulation}))
        ;

        installTask("modification", [this](core::TaskEvent *)
        {
            m_isDirty = !addToGraph();
        })
        .addInputs(core::TaskInput_OnModification::create({&d_simulation}))
        ;

        installTask("disconnection", [this](core::TaskEvent *){
            removeFromGraph();
        })
        .addInputs(core::TaskInput_OnDisconnection::create({&d_simulation}))
        ;


    }

    bool addToGraph()
    {

        if(!m_isDirty)
            return true;
        sofa::simulation::Node * node = NULL;

        if(m_realObject.get() && d_simulation.isConnected() && d_simulation.getValue().getRoot())
        {
            node = d_simulation.getValue().getRoot()->getNodeInGraph(p_insertionPath.getValue());
            if(!node)
            {
                serr<<"Node with path "<<p_insertionPath.getValue()<<" does not exist"<<sendl;
                return false;
            }

            node->addObject(m_realObject);
            for(auto paths : m_sofaLinks)
            {
                if(!p_in_data.getValue().isExternalized(paths.first))
                {
                    sofa::core::objectmodel::BaseData* sofaData = m_realObject->findData(paths.first);
                    if(sofaData)
                    {
                        sofaData->setParent(paths.second);
//                        sofaData->update();
                    }
                }
            }
            return true;

        }
        return false;
    }

    bool removeFromGraph()
    {
        if(m_realObject.get() && d_simulation.isConnected() && d_simulation.getValue().getRoot())
        {
            sofa::simulation::Node * node = d_simulation.getValue().getRoot()->getNodeInGraph(m_oldPath);
            if(!node)
            {
                serr<<"Node with path "<<m_oldPath<<" does not exist"<<sendl;
                return false;
            }
            node->removeObject(m_realObject);
            sofa::core::objectmodel::BaseContext::getDefault()->addObject(m_realObject);
            return true;

        }
        return false;

    }

    bool objectCreation()
    {
        if(!m_isDirty)
            return true;

//        TiXmlDocument* doc = new TiXmlDocument; // the resulting document tree
//        doc->Parse(p_sofaXMLDefinition.getValue().c_str());
        assist::core::helper::TreeElement::SPtr tree = NULL;
        if (! assist::core::helper::XmlLoader::load_document(tree, p_sofaXMLDefinition.getValue())) {
            serr<<"Cannot load file "<<p_sofaXMLDefinition.getValue()<<sendl;
            return false;
        }


        if(tree->childs().size())
        {
            std::string type = tree->childs()[0]->Value();
            std::string classType = "Object";

            if(! sofa::core::ObjectFactory::getInstance()->hasCreator(type))
            {
                serr<<"Object of type "<<type<<" is not in the Sofa Factory"<<sendl;
                return false;
            }

            sofa::simulation::xml::BaseElement* object = sofa::simulation::xml::BaseElement::Create(classType,core::TaskNode::getName(),type);

            m_sofaLinks.clear();

            for (auto it=tree->attributes().cbegin();it!=tree->attributes().cend();it++) {
                if (!(strcmp(it->first.c_str(), "name"))) continue;
                if (!(strcmp(it->first.c_str(), "type"))) continue;
                object->setAttribute(it->first, it->second);
                if (it->first.size() && it->second[0] == '@')
                    m_sofaLinks[it->first] = it->second;
            }



            if(m_realObject.get())
            {
                clearExternalization();
                setObjectExternalization(NULL);
                removeFromGraph();
                //delete m_realObject;
            }

            m_realObject = sofa::core::ObjectFactory::CreateObject(sofa::core::objectmodel::BaseContext::getDefault(),object);
            m_isDirty = !addToGraph();
            setObjectExternalization(m_realObject.get());


            return !m_isDirty;
        }
        else
        {
            serr<<"No element found in XML"<<sendl;
            return false;
        }
    }

    virtual ~SofaExternalObject() = default;



private:
    bool m_isDirty;

    sofa::core::objectmodel::BaseObject::SPtr m_realObject;
    std::map<std::string, std::string> m_sofaLinks;
    std::string m_oldPath;
};

}
