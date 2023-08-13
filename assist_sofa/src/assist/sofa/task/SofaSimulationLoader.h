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
#include <assist/sofa/task/ToSofaData.h>
#include <assist/sofa/task/FromSofaData.h>
#include <assist/core/type/FileName.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/Context.h>


namespace assist::sofaplugin {

class SofaSimulationLoader : public core::TaskNode {
public:

    typedef std::shared_ptr<SofaSimulationLoader> SPtr;
    typedef std::weak_ptr<SofaSimulationLoader> WPtr;

    core::Params<core::Filename> d_filename;
    core::Params<bool> d_reload;
    core::DataLinkOut<DataSofaSimulation> d_simulation;


	SofaSimulationLoader()
    : d_filename(initParams(&d_filename, "filename","scene loaded"))
	, d_reload(initParams(&d_reload, "reload","Simulation data"))
	, d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    {

        m_task =  installTask("load",std::bind(&SofaSimulationLoader::load,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        .addInputs(core::TaskInput_OnModification::create({&d_filename}))
        ;

		d_reload.addCallback(std::bind(&SofaSimulationLoader::reload,this));
    }



    virtual void load(core::TaskEvent *)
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

        d_simulation.beginEdit().setRoot(root);

        d_simulation.endEdit();

	}


	virtual void reload()
	{
		if (d_filename.getValue().empty()) return;
		if (!d_simulation.isConnected()) return;


        std::vector<ToSofaData::SPtr> toSofa;
        std::vector<FromSofaData::SPtr> fromSofa;
		for(auto tasks : core::Context::getRootContext()->getTasks())
		{
            FromSofaData::SPtr from;
            ToSofaData::SPtr to;
            if((from = std::dynamic_pointer_cast<FromSofaData>(tasks)) && (from->d_simulation.getLinked() == d_simulation.getLinked()))
			{
                from->d_simulation.disconnect();
				fromSofa.push_back(from);
			}
            else if((to = std::dynamic_pointer_cast<ToSofaData>(tasks)) && (to->d_simulation.getLinked() == d_simulation.getLinked()))
			{
                to->d_simulation.disconnect();
				toSofa.push_back(to);
			}
		}

        for(auto obj : d_simulation.getValue().getAddedObjects())
		{
            d_simulation.beginEdit().getRoot()->getContext()->removeObject(obj);
		}
        d_simulation.beginEdit().delAddedObjects();

		sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

        simu->unload(d_simulation.beginEdit().getRoot());
        d_simulation.beginEdit().setRoot(NULL);
		sofa::simulation::Node::SPtr root = simu->load(d_filename.getValue());

		if (root == NULL)
		{
			std::cout << "Error loadling sofa file : " << d_filename.getValue() << std::endl;
			return;
		}

		sofa::helper::system::DataRepository.addLastPath(d_filename.getValue());

		sofa::simulation::getSimulation()->init(root.get());

        d_simulation.beginEdit().setRoot(root);

        d_simulation.endEdit();


		for(auto tasks : toSofa)
			tasks->d_simulation.connect(d_simulation.getLinked());

		for(auto tasks : fromSofa)
			tasks->d_simulation.connect(d_simulation.getLinked());


	}

    core::LocalTask::SPtr m_task;

};

}
