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
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

class SofaLoader : public core::TaskNode {
public:

    typedef std::shared_ptr<SofaLoader> SPtr;
    typedef std::weak_ptr<SofaLoader> WPtr;

    core::Params<core::Filename> d_filename;
    core::DataLinkOut<SofaRoot> d_simulation;


    SofaLoader()
    : d_filename(initParams(&d_filename, "filename","scene loaded"))
    , d_simulation(initLink(&d_simulation, "root","Simulation data"))
    {
        installTask("load",std::bind(&SofaLoader::load,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        .addInputs(core::TaskInput_OnModification::create({&d_filename}))
        ;
    }

    void load(core::TaskEvent *) {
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

        d_simulation.beginEdit().setRoot(root);
        d_simulation.endEdit();

        sofa::simulation::getSimulation()->init(root.get());

	}

};

}
