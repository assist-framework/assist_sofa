#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <ros2/flow/BaseObject.h>
#include <SofaSimulationGraph/DAGSimulation.h>
#include <SofaSimulationCommon/init.h>
//#include <SofaCommon/initSofaCommon.h>
//#include <SofaGeneral/initSofaGeneral.h>
#include <sofa/simulation/Node.h>
#include <SofaSimulationGraph/init.h>
#include <sofa/helper/BackTrace.h>

namespace ros2::sofaplugin {

class SofaSimulation : public flow::BaseObject {
public:

    void init() {
        sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

        sofa::simulation::Node::SPtr root = simu->load("/home/hadrien/travail/gitlab.inria.fr/mimesis/ConstraintGeometry/scenes/liver.scn");
        if (root == NULL) return serr << "Error loadling file" << sendl;

//        simu->init(root.get());
    }

};

}
