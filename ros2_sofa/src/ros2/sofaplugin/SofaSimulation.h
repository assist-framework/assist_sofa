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
#include <sofa/simulation/events/SimulationInitTexturesDoneEvent.h>
#include <sofa/simulation/PropagateEventVisitor.h>

namespace ros2::sofaplugin {

class DataSofaSimulation {
public:

    friend std::istream& operator >> ( std::istream& in, DataSofaSimulation & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const DataSofaSimulation & ) { return out; }

    sofa::simulation::Node::SPtr getRoot() const { return m_root; }

    bool load(const std::string &  filename) {
        sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

        m_root = simu->load(filename);
        if (m_root == NULL) return false;

        sofa::helper::system::DataRepository.addLastPath(filename);

        return true;
    }

private:
    sofa::simulation::Node::SPtr m_root;
};

class SofaSimulation : public flow::BaseObject {
public:

    Data<std::string> d_filename;
    Data<DataSofaSimulation> d_simulation;
    DataCallback c_callback;

    SofaSimulation()
    : d_filename(initData(&d_filename, "filename","scene loaded"))
    , d_simulation(initData(&d_simulation, "simulation","Simulation data")) {
        c_callback.addInput(&d_filename);
        c_callback.addCallback([=]() {
            if (!d_simulation.beginEdit()->load(d_filename.getValue()))
                serr << "Error loadling file" << sendl;

            d_simulation.endEdit();
        });
    }


    void init() {
        d_filename.setValue("/home/hadrien/travail/gitlab.inria.fr/mimesis/ConstraintGeometry/scenes/liver.scn");
    }

};

}
