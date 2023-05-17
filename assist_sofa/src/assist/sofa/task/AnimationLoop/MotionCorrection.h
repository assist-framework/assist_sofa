#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <assist/core/model/TaskNode.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/graph/DAGNode.h>

#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/core/type/FileName.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/Link.h>
#include <boost/intrusive_ptr.hpp>
#include <assist/core/model/TaskPolicy.h>


namespace assist::sofaplugin {

class MotionCorrection : public core::TaskNode
{
public:


	core::DataLinkInOut<core::DataRTScheduler> d_scheduler;
	core::DataLinkInOut<DataSofaSimulation> d_simulation;
	core::Params<bool> p_animate;

	sofa::core::behavior::ConstraintSolver* l_constraintSolver;

	MotionCorrection()
	: d_scheduler(initLink(&d_scheduler, "scheduler","Simulation data"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
	, p_animate(initParams(&p_animate, false, "animate","Simulation data"))
	{
        installTask({&d_scheduler}, std::bind(&MotionCorrection::execute,this))
                .addPolicy<core::TaskPolicy_Required>(std::list<core::BaseLink*>{&d_simulation,&d_scheduler});
    }

	virtual void execute()
	{
        if (!((d_simulation.getValue().getRoot() == NULL) || (!p_animate.getValue()) ))
		{
            d_simulation.getValue().stepSimulation();
		}
	}

};

}
