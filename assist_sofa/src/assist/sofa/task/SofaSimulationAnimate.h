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
#include <assist/core/model/TaskPolicy.h>
#include <assist/sofa/task/SofaBaseAnimate.h>


namespace assist::sofaplugin {

class SofaSimulationAnimate : public SofaBaseAnimate {
public:

	SofaSimulationAnimate() {}

	virtual void animate() override
	{
            d_simulation.getValue().stepSimulation();
	}

};

}
