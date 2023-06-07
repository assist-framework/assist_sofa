#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/vector.h>
#include <tinyxml/tinyxml.h>
#include <sofa/simulation/common/xml/XML.h>
#include <sofa/simulation/common/xml/BaseElement.h>
#include <sofa/helper/system/PluginManager.h>


namespace assist::sofaplugin
{


class SofaDataWrapper
{
public:
    friend std::istream& operator >> ( std::istream& in, SofaDataWrapper & d)
    {
        std::string key0;
        std::string key1;
        std::string key2;

        while(std::getline(in,key0,'|') && std::getline(in,key1,'|') && std::getline(in,key2,'|'))
        {
            d.m_conversionsKeys[key0] = std::make_pair(key1,key2);
        }

        return in;
    }

    friend std::ostream& operator << ( std::ostream& out, const SofaDataWrapper & d)
    {
        for(auto key :  d.m_conversionsKeys)
        {
            out << key.first << "|" << key.second.first<< "|"<< key.second.second<<"|";
        }
        return out;
    }

    void addDataExposition(std::string dataName, sofaFactoryKey conversionKey)
    {
        m_conversionsKeys[dataName] = conversionKey;
    }

    bool isExternalized(std::string i) const
    {
        return m_conversionsKeys.find(i) != m_conversionsKeys.end();
    }

    void delIndex(std::string i)
    {
        m_conversionsKeys.erase(i);
    }

    void clear()
    {
        m_conversionsKeys.clear();
    }

    void setSofaObject(sofa::core::objectmodel::BaseObject::SPtr object)
    {
        m_object = object;
    }

    sofa::core::objectmodel::BaseObject::SPtr getSofaObject()
    {
        return m_object;
    }

    std::map<std::string,sofaFactoryKey> m_conversionsKeys;
    sofa::core::objectmodel::BaseObject::SPtr m_object;
};

class SofaExternalObject : public core::TaskNode
{
public:

//	Params<SofaDataType> p_object_type;
	Params<SofaDataWrapper> p_in_data;
	Params<SofaDataWrapper> p_out_data;

	Params<std::string> p_sofaXMLDefinition;
	Params<std::string> p_insertionPath;
	Params<std::vector<std::string> > p_requiredPlugins;
	core::DataLinkInOut<DataSofaSimulation> d_simulation;

	SofaExternalObject()
	: p_in_data(initParams(&p_in_data,"in_data","template of sofa object to create"))
    , p_out_data(initParams(&p_out_data,"out_data","template of sofa object to create"))
    , p_sofaXMLDefinition(initParams(&p_sofaXMLDefinition,"sofaXMLDefinition","template of sofa object to create"))
	, p_insertionPath(initParams(&p_insertionPath,"insertionPath","path in the root node to insert the sofa object"))
    , p_requiredPlugins(initParams(&p_requiredPlugins,"requiredPlugins","path in the root node to insert the sofa object"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , m_object(NULL)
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

        p_in_data.addCallback([this]() { updateInputs(); });
        p_out_data.addCallback([this](){ updateOutputs();});


        p_insertionPath.addCallback([this]()
        {
            removeFromGraph();
            addToGraph();
            m_oldPath = p_insertionPath.getValue();
        });

        installTask({&d_simulation},[this](){addToGraph();})
        .addPolicy<core::TaskPolicy_OnConnection>();
        installTask({&d_simulation},[this]()
        {
            removeFromGraph();
            addToGraph();
        })
        .addPolicy<core::TaskPolicy_OnModification>();
        installTask({&d_simulation},[this](){removeFromGraph();})
        .addPolicy<core::TaskPolicy_OnDisconnection>();


	}

	bool addToGraph()
	{
		sofa::simulation::Node * node = NULL;

		if(m_object && d_simulation.isConnectedToData() && d_simulation.getValue().getRoot())
		{
			node = d_simulation.getValue().getRoot()->getNodeInGraph(p_insertionPath.getValue());
			if(!node)
			{
				serr<<"Node with path "<<p_insertionPath.getValue()<<" does not exist"<<sendl;
				return false;
			}

			node->addObject(m_object);
            for(auto paths : m_sofaLinks)
            {
                if(!p_in_data.getValue().isExternalized(paths.first))
                {
                    sofa::core::objectmodel::BaseData* sofaData = m_object->findData(paths.first);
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
		if(m_object && d_simulation.isConnectedToData() && d_simulation.getValue().getRoot())
		{
            sofa::simulation::Node * node = d_simulation.getValue().getRoot()->getNodeInGraph(m_oldPath);
            if(!node)
            {
                serr<<"Node with path "<<m_oldPath<<" does not exist"<<sendl;
                return false;
            }
            node->removeObject(m_object);
			return true;

		}
		return false;

	}

    bool updateInputs()
    {

        if(!m_object)
            return false;

        //Update
        std::set<DataSofa::SPtr> deleteLink;
        std::set<std::string> currentLinks;
        for(auto sofaData : m_in_data)
        {
            if(!p_in_data.getValue().isExternalized(sofaData->getSofaDataName()))
                deleteLink.insert(sofaData);
            else
                currentLinks.insert(sofaData->getSofaDataName());
        }
        for(auto sofaData : deleteLink)
        {
            m_in_data.erase(sofaData);
        }

        //Add new
        for(auto link : p_in_data.beginEdit().m_conversionsKeys)
        {
            if(currentLinks.find(link.first) == currentLinks.end())
            {
                DataSofa::SPtr data = SofaDataFactory::createToSofaData(link.second,this,"in_"+link.first);
                if(data)
                {
                    data->setData(m_object->findData(link.first));
                    m_in_data.insert(data);
                }
                else
                {
                    return false;
                }
            }
        }

        return true;
    }

    bool updateOutputs()
    {
        if(!m_object)
            return false;
        //Update
        std::set<DataSofa::SPtr> deleteLink;
        std::set<std::string> currentLinks;
        for(auto sofaData : m_out_data)
        {
            if(!p_out_data.getValue().isExternalized(sofaData->getSofaDataName()))
                deleteLink.insert(sofaData);
            else
                currentLinks.insert(sofaData->getSofaDataName());
        }
        for(auto sofaData : deleteLink)
        {
            m_out_data.erase(sofaData);
        }

        //Add new
        for(auto link : p_out_data.beginEdit().m_conversionsKeys)
        {
            if(currentLinks.find(link.first) == currentLinks.end())
            {
                DataSofa::SPtr data = SofaDataFactory::createFromSofaData(link.second,this,"out_"+link.first);
                if(data)
                {
                    data->setData(m_object->findData(link.first));
                    m_out_data.insert(data);
                }
                else
                {
                    return false;
                }
            }
        }
        return true;

    }


    void setObjectExternalization(sofa::core::objectmodel::BaseObject::SPtr object)
    {
        p_in_data.beginEdit().setSofaObject(object);
        p_out_data.beginEdit().setSofaObject(object);
        p_in_data.endEdit();
        p_out_data.endEdit();
    }

    void clearExternalization()
    {
        p_in_data.beginEdit().clear();
        p_out_data.beginEdit().clear();
        p_in_data.endEdit();
        p_out_data.endEdit();
    }

    bool objectCreation()
    {
		if(!m_isDirty)
            return true;

        TiXmlDocument* doc = new TiXmlDocument; // the resulting document tree
        doc->Parse(p_sofaXMLDefinition.getValue().c_str());



        if(doc->FirstChildElement())
        {
            std::string type = doc->FirstChildElement()->ValueStr();
            std::string classType = "Object";

            if(! sofa::core::ObjectFactory::getInstance()->hasCreator(type))
            {
                serr<<"Object of type "<<type<<" is not in the Sofa Factory"<<sendl;
                return false;
            }

            sofa::simulation::xml::BaseElement* object = sofa::simulation::xml::BaseElement::Create(classType,core::TaskNode::getName(),type);

            m_sofaLinks.clear();

            for (TiXmlAttribute *attr = doc->FirstChildElement()->FirstAttribute(); attr; attr = attr->Next())
            {
                if (attr->Value() == nullptr) continue;
                if (!(strcmp(attr->Name(), "name"))) continue;
                if (!(strcmp(attr->Name(), "type"))) continue;
                object->setAttribute(attr->Name(), std::string(attr->Value()));
                if( std::string(attr->Value()).size() && std::string(attr->Value())[0] == '@')
                    m_sofaLinks[std::string(attr->Name())] = std::string(attr->Value());
            }



            if(m_object)
            {
                clearExternalization();
				removeFromGraph();
            }

            m_object = sofa::core::ObjectFactory::CreateObject(NULL,object);
			addToGraph();
            setObjectExternalization(m_object);

            m_isDirty = false;
            return true;
        }
        else
        {
            serr<<"No element found in XML"<<sendl;
            return false;
        }
    }

	virtual ~SofaExternalObject() = default;



private:

    sofa::core::objectmodel::BaseObject::SPtr m_object;
    bool m_isDirty;

	std::set<DataSofa::SPtr> m_in_data;
	std::set<DataSofa::SPtr> m_out_data;

    std::map<std::string, std::string> m_sofaLinks;
    std::string m_oldPath;
};

}