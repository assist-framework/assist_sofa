#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <ros2/flow/BaseObject.h>
#include <SofaSimulationGraph/DAGSimulation.h>
#include <SofaSimulationCommon/init.h>
#include <sofa/simulation/Node.h>
#include <SofaSimulationGraph/init.h>
#include <ros2/flow/data/DataCallback.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <ros2/flow/data/DataFileName.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/graph/DAGNode.h>

namespace ros2::sofaplugin {

class SofaSimulation : public flow::BaseObject {
public:

    class DataSofaSimulation {
    public:

        friend std::istream& operator >> ( std::istream& in, DataSofaSimulation & ) { return in; }

        /// Write to an output stream
        friend std::ostream& operator << ( std::ostream& out, const DataSofaSimulation & ) { return out; }

        sofa::simulation::Node::SPtr getRoot() const { return m_root; }

        void setRoot(sofa::simulation::Node::SPtr s) { m_root = s; }

    private:
       sofa::simulation::Node::SPtr m_root;
    };

    Data<unsigned> d_scheduler;
    Data<flow::Filename> d_filename;
    Data<DataSofaSimulation> d_simulation;
    DataCallback c_callback;
    DataCallback c_scheduler;

    SofaSimulation()
    : d_scheduler(initData(&d_scheduler, "scheduler","Scheduler"))
    , d_filename(initData(&d_filename, "filename","scene loaded"))
    , d_simulation(initData(&d_simulation, "simulation","Simulation data")) {
        d_simulation.setOption(flow::DataOption::OUT|flow::DataOption::NO_SAVE);

        m_root = NULL;

        c_scheduler.addInput(&d_scheduler);
        c_scheduler.addCallback(std::bind(&SofaSimulation::stepSimulation,this));

        c_callback.addInput(&d_filename);
        c_callback.addCallback([=]() {
            if (d_filename.getValue().empty()) return;

            if (!load(d_filename.getValue()))
                serr << "Error loadling sofa file : " << d_filename.getValue() << sendl;
        });
    }


    bool load(const std::string &  filename) {
        sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

        m_root = simu->load(filename);
        if (m_root == NULL) return false;

        sofa::helper::system::DataRepository.addLastPath(filename);

        sofa::simulation::getSimulation()->init(m_root.get());

//        sofa::simulation::getSimulation()->initNode(m_root.get());

//        m_root = sofa::core::objectmodel::New<sofa::simulation::graph::DAGNode>();

        d_simulation.beginEdit()->setRoot(m_root);
        d_simulation.endEdit();

        return true;
    }

    sofa::simulation::Node::SPtr getRoot() const { return m_root; }

    void stepSimulation() {
        if (m_root == NULL) return;
        sofa::simulation::getSimulation()->animate(m_root.get(),m_root->getDt());
        d_simulation.beginEdit();
        d_simulation.endEdit();
    }

    void reset() {
        if (m_root == NULL) return;
        sofa::simulation::getSimulation()->reset(m_root.get());
    }

private:
    sofa::simulation::Node::SPtr m_root;
};

}
