#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>

namespace assist::sofaplugin
{

class SofaExternalObject : public core::TaskNode
{
public:

//	Params<SofaDataType> p_object_type;
//	Params<SofaDataWrapper> p_in_args;
//	Params<SofaDataWrapper> p_out_args;

	Params<std::string> p_sofaClassName;
	core::DataLinkInOut<DataSofaSimulation> d_simulation;

	SofaExternalObject()
	: p_sofaClassName(initParams(&p_sofaClassName,"sofaClassName","types of sofa object to create"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
	{
		p_sofaClassName.addCallback([this]()
		{
			if(sofa::core::ObjectFactory::getInstance()->hasCreator(p_sofaClassName.getValue()))
			{
				std::cout<<"Available templates"<<sofa::core::ObjectFactory::getInstance()->getEntry(p_sofaClassName.getValue()).
			}
			else
			{
				serr<<p_sofaClassName.getValue()<<" is not in the Sofa factory";
			}
		})

	}
//	: p_in_args(initParams(&p_in_args,"input","types of input params"))
//	, p_out_args(initParams(&p_out_args,"ouput","types of output params"))


	virtual ~SofaExternalObject() = default;



private:


//	std::vector<core::BaseDataLinkIn*> m_in_args;
//	std::vector<core::BaseDataLinkOut*> m_out_args;
};

}