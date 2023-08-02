#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>
#include <assist/sofa/data/SofaSimulation.h>

namespace assist::sofaplugin {

class SofaSimulationDrawer : virtual public core::TaskNode
{
public:

	core::DataLinkIn<DataSofaSimulation> d_input;

	SofaSimulationDrawer()
	: d_input(initLink(&d_input,"input","Input pose of the camera"))
	{}


	virtual ~SofaSimulationDrawer() = default;

	virtual bool isDataAvail()
	{
        return d_input.isConnected();
	}

	virtual const DataSofaSimulation& getData()
	{
		return d_input.getValue();
	}
};


}
