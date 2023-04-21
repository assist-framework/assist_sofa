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
#include <assist/core/type/FileName.h>
#include <assist/core/model/TaskPolicy.h>


namespace assist::sofaplugin {

class SofaSimulationLoader : public core::TaskNode {
public:



    core::DataLinkOut<DataSofaSimulation> d_simulation;
    core::Params<core::Filename> d_filename;


	SofaSimulationLoader()
    : d_filename(initParams(&d_filename, "filename","scene loaded"))
    , d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    {

        m_task =  installTask({ }, std::bind(&SofaSimulationLoader::execute,this))
                .addPolicy<core::TaskPolicy_Required>(std::list<core::BaseLink*>{&d_simulation});



        d_filename.addCallback([=](){ m_task.execute();});
    }

    virtual void init() override
    {
        m_task.execute();
    }

    virtual void execute()
	{
		if (d_filename.getValue().empty()) return;
		if (!d_simulation.isConnected()) return;


		sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

		sofa::simulation::Node::SPtr root = simu->load(d_filename.getValue());
		if (root == NULL)
		{
			std::cout << "Error loadling sofa file : " << d_filename.getValue() << std::endl;
			return;
		}

		sofa::helper::system::DataRepository.addLastPath(d_filename.getValue());

		sofa::simulation::getSimulation()->init(root.get());

		d_simulation->beginEdit().setRoot(root);

		d_simulation->endEdit();

	}
    core::TaskNode::LocalTask::SPtr m_task;

};

}
