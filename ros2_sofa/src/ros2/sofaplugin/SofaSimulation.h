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
#include <ros2/flow/DataCallback.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>

namespace ros2::sofaplugin {

class SofaSimulation : public flow::BaseObject {
public:

    Data<std::string> d_filename;
    DataCallback c_callback;

    SofaSimulation()
    : d_filename(initData(&d_filename, "filename","help")) {
        c_callback.addInput(&d_filename);
        c_callback.addCallback([=]() {
            sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

            m_root = simu->load(d_filename.getValue());
            if (m_root == NULL) return serr << "Error loadling file" << sendl;
        });
    }


    void init() {
        d_filename.setValue("/home/hadrien/travail/gitlab.inria.fr/mimesis/ConstraintGeometry/scenes/liver.scn");

        sofa::helper::system::DataRepository.addLastPath("/home/hadrien/travail/gitlab.inria.fr/mimesis/ConstraintGeometry/scenes");
    }

    sofa::simulation::Node::SPtr getRoot() { return m_root; }

private:
    sofa::simulation::Node::SPtr m_root;
};

}
