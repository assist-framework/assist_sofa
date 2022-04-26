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
#include <sofa/core/behavior/BaseAnimationLoop.h>

namespace ros2::sofaplugin {

class DataSofaSimulation {
public:

    typedef enum {
        All,
        Visual,
        VisualModels,
        Behavior,
        BehaviorModels,
        ForceFields,
        InteractionForceFields,
        Collision,
        CollisionModels,
        BoundingCollisionModels,
        Mapping,
        Mappings,
        MechanicalMappings,
        Options,
        AdvancedRendering,
        WireFrame,
        Normals,
        N_VISUAL_FLAG,
    } VISUAL_FLAG;

    DataSofaSimulation() {
        for (unsigned i=0;i<N_VISUAL_FLAG;i++) m_display[i] = false;
        m_display[VisualModels] = true;
    }

    friend std::istream& operator >> ( std::istream& in, DataSofaSimulation & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const DataSofaSimulation & ) { return out; }

    sofa::simulation::Node::SPtr getRoot() const { return m_root; }

    bool load(const std::string &  filename) {
        sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

        m_root = simu->load(filename);
        if (m_root == NULL) return false;

        sofa::helper::system::DataRepository.addLastPath(filename);

        sofa::simulation::getSimulation()->init(m_root.get());

        sofa::simulation::getSimulation()->initNode(m_root.get());

        return true;
    }

    bool isVisualActive(unsigned flag) const {
        return m_display[flag];
    }

    void setVisualFlag(unsigned flag,bool val) const {
        m_display[flag] = val;
    }

    void step(double dt) const {
//        sofa::core::ExecParams* params = sofa::core::execparams::defaultInstance();

//        sofa::core::behavior::BaseAnimationLoop* aloop = m_root->getAnimationLoop();
//        if(aloop)
//            aloop->step(params,dt);
        sofa::simulation::getSimulation()->animate(m_root.get(), dt);
    }

private:
    sofa::simulation::Node::SPtr m_root;
    mutable bool m_display[N_VISUAL_FLAG];
};

class SofaSimulation : public flow::BaseObject {
public:

    Data<unsigned> d_scheduler;
    Data<std::string> d_filename;
    Data<DataSofaSimulation> d_simulation;
    DataCallback c_callback;
    DataCallback c_scheduler;

    SofaSimulation()
    : d_scheduler(initData(&d_scheduler, "scheduler","Scheduler"))
    , d_filename(initData(&d_filename, "filename","scene loaded"))
    , d_simulation(initData(&d_simulation, "simulation","Simulation data")) {

        c_scheduler.addInput(&d_scheduler);
        c_scheduler.addCallback([=]() {
            d_simulation.getValue().step(0.01);
        });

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
