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

#include <assist/sofa/task/BaseSofaObject.h>

namespace assist::sofaplugin
{

class SofaInternalObject : public BaseSofaObject
{
public:


	Params<std::string> p_objectPath;
	core::DataLinkInOut<DataSofaSimulation> d_simulation;

	SofaInternalObject()
	: p_objectPath(initParams(&p_objectPath,"insertionPath","path in the root node to insert the sofa object"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , m_initialized(false)
    , m_object(NULL)
    {
        p_objectPath.addCallback([this]()
        {
			if(m_initialized)
            	clearExternalization();
            m_object = NULL;
            if(getFromGraph())
			{
				m_initialized = true;
				setObjectExternalization(m_object);
			}
        });

        installTask("modification", [this](core::TaskEvent *)
		{
            if(!m_object && getFromGraph())
			{
				m_initialized = true;
				setObjectExternalization(m_object);
			}
        })
        .addInputs(core::TaskInput_OnModification::create({&d_simulation}))
        .addInputs(core::TaskInput_OnConnection::create({&d_simulation}))
        ;

        installTask("disconnection", [this](core::TaskEvent *)
		{
			if(m_initialized)
				clearExternalization();
			m_object = NULL;
		})
        .addInputs(core::TaskInput_OnDisconnection::create({&d_simulation}))
        ;
	}

	bool getFromGraph()
	{
        sofa::core::objectmodel::BaseObject * node = NULL;

        if(d_simulation.isConnected() && d_simulation.getValue().getRoot())
		{
			node = d_simulation.getValue().getRoot()->get<sofa::core::objectmodel::BaseObject>(p_objectPath.getValue());
			if(!node)
			{
				serr<<"Object with path "<<p_objectPath.getValue()<<" does not exist"<<sendl;
				return false;
			}
            if(m_object)
            {
                clearExternalization();
                setObjectExternalization(NULL);
            }

            m_object = node;
            setObjectExternalization(m_object);


			return true;
		}


		return false;
	}



	virtual ~SofaInternalObject() = default;



private:
    bool m_initialized;
    sofa::core::objectmodel::BaseObject* m_object;

    std::map<std::string, std::string> m_sofaLinks;
    std::string m_oldPath;
};

}
