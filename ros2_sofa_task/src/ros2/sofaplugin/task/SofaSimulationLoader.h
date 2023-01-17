#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <ros2/flow/model/TaskNode.h>
#include <SofaSimulationGraph/DAGSimulation.h>
#include <SofaSimulationCommon/init.h>
#include <sofa/simulation/Node.h>
#include <SofaSimulationGraph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/graph/DAGNode.h>

#include <ros2/sofaplugin/data/SofaSimulation.h>
#include <ros2/flow/type/FileName.h>


namespace ros2::sofaplugin {

class SofaSimulationLoader : public flow::TaskNode {
public:



    flow::DataLinkOut<DataSofaSimulation> d_simulation;
    flow::Params<flow::Filename> d_filename;


	SofaSimulationLoader()
    : d_filename(initParams(&d_filename, "filename","scene loaded"))
    , d_simulation(initLink(&d_simulation, "simulation","Simulation data")) {
        d_simulation.setOption(flow::LinkOption::REQUIRED);

        d_filename.addCallback(std::bind(&SofaSimulationLoader::execute, this));
    }

	virtual void init() override
	{
		notify_link();
	}


	virtual void execute() override
	{
		if (d_filename.getValue().empty()) return;
		if (!d_simulation.isSatisfied()) return;


		sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

		sofa::simulation::Node::SPtr root = simu->load(d_filename.getValue());
		if (root == NULL)
		{
			serr << "Error loadling sofa file : " << d_filename.getValue() << sendl;
			return;
		}

		sofa::helper::system::DataRepository.addLastPath(d_filename.getValue());

		sofa::simulation::getSimulation()->init(root.get());

		d_simulation->beginEdit().setRoot(root);

		std::cout<<"d_simulation : "<<d_simulation.operator->()<<std::endl;
		std::cout<<"d_simulation void : "<<d_simulation->getValueVoid()<<std::endl;

		d_simulation->endEdit();

	}

};

}
