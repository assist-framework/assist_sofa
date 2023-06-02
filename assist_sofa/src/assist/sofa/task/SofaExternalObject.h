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

namespace assist::sofaplugin
{

class SofaExternalObject : public core::TaskNode
{
public:

//	Params<SofaDataType> p_object_type;
//	Params<SofaDataWrapper> p_in_args;
//	Params<SofaDataWrapper> p_out_args;

	Params<std::string> p_sofaXMLDefinition;
	Params<std::string> p_insertionPath;
	Params<std::vector<std::string> > p_requiredPlugins;
	core::DataLinkInOut<DataSofaSimulation> d_simulation;

	SofaExternalObject()
	: p_sofaXMLDefinition(initParams(&p_sofaXMLDefinition,"sofaXMLDefinition","template of sofa object to create"))
	, p_insertionPath(initParams(&p_insertionPath,"insertionPath","path in the root node to insert the sofa object"))
    , p_requiredPlugins(initParams(&p_requiredPlugins,"requiredPlugins","path in the root node to insert the sofa object"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , m_object(NULL)
	{
        m_isDirty = true;

        p_requiredPlugins.addCallback([this](){m_isDirty = true;}); //TODO add required plugins to the graph

		p_sofaXMLDefinition.addCallback([this](){ m_isDirty = true;
                                                  m_isDirty = !objectCreation();});
        installTask({&d_simulation},[this](){m_isDirty = !objectCreation();})
        .addPolicy<core::TaskPolicy_OnConnectionAndModification>();


	}

    bool objectCreation()
    {
        if(!m_isDirty)
            return false;

        if(!d_simulation.isConnectedToData())
            return false;

        if(!d_simulation.getValue().getRoot())
            return false;

        sofa::simulation::Node * node = d_simulation.getValue().getRoot()->getNodeInGraph(p_insertionPath.getValue());

        if(!node)
        {
            serr<<"Node with path "<<p_insertionPath.getValue()<<" does not exist"<<sendl;
            return false;
        }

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

            for (TiXmlAttribute *attr = doc->FirstChildElement()->FirstAttribute(); attr; attr = attr->Next())
            {
                if (attr->Value() == nullptr) continue;
                if (!(strcmp(attr->Name(), "name"))) continue;
                if (!(strcmp(attr->Name(), "type"))) continue;
                object->setAttribute(attr->Name(), std::string(attr->Value()));
            }


            if(m_object)
                d_simulation.getValue().getRoot()->removeObject(m_object);

            m_object = sofa::core::ObjectFactory::CreateObject(node,object);
            m_isDirty = false;
            return true;
        }
        else
        {
            serr<<"No element found in XML"<<sendl;
            return false;
        }
    }

//	: p_in_args(initParams(&p_in_args,"input","types of input params"))
//	, p_out_args(initParams(&p_out_args,"ouput","types of output params"))


	virtual ~SofaExternalObject() = default;



private:

    sofa::core::objectmodel::BaseObject::SPtr m_object;
    bool m_isDirty;

//	std::vector<core::BaseDataLinkIn*> m_in_args;
//	std::vector<core::BaseDataLinkOut*> m_out_args;
};

}