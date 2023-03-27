#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <ros2/flow/model/TaskNode.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/graph/DAGNode.h>

#include <ros2/sofaplugin/data/SofaSimulation.h>
#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/type/FileName.h>
#include <ros2/sofaplugin/data/SofaSimulation.h>
#include <sofa/core/objectmodel/Link.h>
#include <boost/intrusive_ptr.hpp>


namespace ros2::sofaplugin {

class MotionCorrection : public flow::TaskNode
{
public:


	flow::DataLinkInOut<flow::DataRTScheduler> d_scheduler;
	flow::DataLinkInOut<DataSofaSimulation> d_simulation;
	flow::Params<bool> p_animate;

	sofa::core::behavior::ConstraintSolver* l_constraintSolver;

	MotionCorrection()
	: d_scheduler(initLink(&d_scheduler, "scheduler","Simulation data"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
	, p_animate(initParams(&p_animate, false, "animate","Simulation data"))
	{
		d_simulation.setOption(flow::LinkOption::REQUIRED|flow::LinkOption::NO_CALLBACK);
	}

	virtual void execute() override
	{
		if (!((d_simulation->getValue().getRoot() == NULL) || (!p_animate.getValue()) ))
		{
			d_simulation->getValue().stepSimulation();
		}
	}

};

}
