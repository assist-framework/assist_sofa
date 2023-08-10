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
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/model/TaskEvent.h>


namespace assist::sofaplugin {

class SofaBaseAnimate : public core::TaskNode {
public:


    core::DataLinkInOut<core::DataRTScheduler> d_scheduler;
    core::DataLinkInOut<DataSofaSimulation> d_simulation;
    core::DataOut<double> d_time;
    core::Params<bool> p_animate;


    SofaBaseAnimate()
    : d_scheduler(initLink(&d_scheduler, "scheduler","Simulation data"))
    , d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , d_time(initLink(&d_time, "time","Simulation data"))
    , p_animate(initParams(&p_animate, false, "animate","Simulation data"))
    {

        installTask("execute", std::bind(&SofaBaseAnimate::execute,this,std::placeholders::_1))
        .addInputs(core::TaskInput_OnModification::create({&d_scheduler}))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation,&d_scheduler}))
        ;
    }

//    virtual ~SofaBaseAnimate() {
//        for (auto it=m_listener.cbegin();it!=m_listener.cend();it++)
//            (*it)->notify_data_deleted(NULL);
//    }

    virtual void execute(core::TaskEvent *)
    {
        if (!((d_simulation.getValue().getRoot() == NULL) || (!p_animate.getValue()) ))
        {
            animate();
			d_time.setValue(d_simulation.getValue().getRoot()->getTime());
        }
    }


//    inline void addListener(core::DataListener * l) { m_listener.insert(l); }

//    inline void delListener(core::DataListener * l) { m_listener.erase(l); }

//    inline void notify_listeners()
//    {
//        core::TaskEvent::SPtr tempEvent = core::TaskEvent_Modification::create(NULL);
//        for (auto it=this->m_listener.cbegin();it!=this->m_listener.cend();it++)
//        {
//            (*it)->notify_data(tempEvent);
//        }
//    }

    virtual void animate() = 0;
protected:
//    std::set<core::DataListener*> m_listener;



};

}
