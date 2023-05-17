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
//#include <sofa/component/animationloop/FreeMotionAnimationLoop.h>
#include <sofa/core/visual/VisualParams.h>

#include <sofa/component/constraint/lagrangian/solver/LCPConstraintSolver.h>

#include <sofa/core/ObjectFactory.h>
#include <sofa/core/VecId.h>
#include <sofa/core/behavior/MultiVec.h>

#include <sofa/helper/ScopedAdvancedTimer.h>
#include <sofa/simulation/UpdateInternalDataVisitor.h>
#include <sofa/simulation/BehaviorUpdatePositionVisitor.h>
#include <sofa/simulation/MechanicalOperations.h>
#include <sofa/simulation/VectorOperations.h>
#include <sofa/simulation/AnimateBeginEvent.h>
#include <sofa/simulation/AnimateEndEvent.h>
#include <sofa/simulation/PropagateEventVisitor.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/simulation/UpdateMappingVisitor.h>
#include <sofa/simulation/UpdateMappingEndEvent.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/simulation/TaskScheduler.h>
#include <sofa/simulation/CollisionVisitor.h>
#include <sofa/simulation/SolveVisitor.h>
#include <sofa/simulation/MainTaskSchedulerFactory.h>

#include <sofa/simulation/mechanicalvisitor/MechanicalVInitVisitor.h>
using sofa::simulation::mechanicalvisitor::MechanicalVInitVisitor;

#include <sofa/simulation/mechanicalvisitor/MechanicalBeginIntegrationVisitor.h>
using sofa::simulation::mechanicalvisitor::MechanicalBeginIntegrationVisitor;

#include <sofa/simulation/mechanicalvisitor/MechanicalVOpVisitor.h>
using sofa::simulation::mechanicalvisitor::MechanicalVOpVisitor;

#include <sofa/simulation/mechanicalvisitor/MechanicalComputeGeometricStiffness.h>
using sofa::simulation::mechanicalvisitor::MechanicalComputeGeometricStiffness;

#include <sofa/simulation/mechanicalvisitor/MechanicalEndIntegrationVisitor.h>
using sofa::simulation::mechanicalvisitor::MechanicalEndIntegrationVisitor;

#include <assist/core/model/TaskPolicy.h>


using namespace sofa;

namespace assist::sofaplugin {

class FreeMotion : public core::TaskNode {
public:


	core::DataLinkInOut<core::DataRTScheduler> d_scheduler;
	core::DataLinkInOut<DataSofaSimulation> d_simulation;
	core::Params<bool> p_animate;
	core::Params<bool> d_parallelCollisionDetectionAndFreeMotion; ///<If true, executes free motion and collision detection in parallel
	core::Params<bool> d_parallelODESolving; ///<If true, executes free motion and collision detection in parallel
	core::Params<bool> d_threadSafeVisitor; ///<If true, executes free motion and collision detection in parallel


	sofa::core::behavior::ConstraintSolver* l_constraintSolver;


	FreeMotion()
	: d_scheduler(initLink(&d_scheduler, "scheduler","Simulation data"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
	, p_animate(initParams(&p_animate, false, "animate","Simulation data"))
	, d_parallelCollisionDetectionAndFreeMotion(initParams(&d_parallelCollisionDetectionAndFreeMotion, false, "parallelCollisionDetectionAndFreeMotion","Simulation data"))
	, d_parallelODESolving(initParams(&d_parallelODESolving, false, "parallelODESolving","Simulation data"))
	, d_threadSafeVisitor(initParams(&d_threadSafeVisitor, false, "threadSafeVisitor","Simulation data"))
	, m_init(false)
	{
        installTask({&d_scheduler}, std::bind(&FreeMotion::execute,this))
                .addPolicy<core::TaskPolicy_Required>(std::list<core::BaseLink*>{&d_simulation});
    }

	virtual void init()
	{
		sofa::simulation::common::VectorOperations vop(sofa::core::execparams::defaultInstance(), d_simulation.getValue().getRoot()->getRootContext());

		sofa::core::behavior::MultiVecDeriv dx(&vop, sofa::core::VecDerivId::dx());
		dx.realloc(&vop, !d_threadSafeVisitor.getValue(), true);

		sofa::core::behavior::MultiVecDeriv df(&vop, sofa::core::VecDerivId::dforce());
		df.realloc(&vop, !d_threadSafeVisitor.getValue(), true);

		l_constraintSolver  = d_simulation.getValue().getRoot()->get<sofa::core::behavior::ConstraintSolver>(sofa::core::objectmodel::BaseContext::SearchDown);
		if (!l_constraintSolver)
		{
			std::cout << "A ConstraintSolver is required by " << this->getClassName() << " but has not been found:"
																						   " a default LCPConstraintSolver could not be automatically added in the scene. To remove this error, add"
																						   " a ConstraintSolver in the scene. The list of available constraint solvers is: "
						<< sofa::core::ObjectFactory::getInstance()->listClassesDerivedFrom<sofa::core::behavior::ConstraintSolver>();

		}
		m_init = true;
	}


	virtual void freeMotion(const sofa::core::ExecParams* params, SReal dt, sofa::simulation::Node::SPtr root)
	{

	}

	virtual void execute()
	{
		if(!m_init)
			init();

        if (l_constraintSolver && (d_simulation.getValue().getRoot() != NULL) && p_animate.getValue() )
		{
			sofa::core::ExecParams* params = sofa::core::execparams::defaultInstance();
            freeMotion(params,d_simulation.getValue().getRoot()->getDt(),d_simulation.getValue().getRoot());
		}
	}

	bool m_init;

};

}
