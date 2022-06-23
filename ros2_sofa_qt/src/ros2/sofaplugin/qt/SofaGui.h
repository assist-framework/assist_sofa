#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/gui/BaseGUI.h>
#include <sofa/gui/GUIManager.h>
//#include <QMainWindow>
#include <sofa/gui/qt/RealGUI.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/qt/QTScheduler.h>

namespace ros2::sofaplugin {

class SofaGui : public flow::BaseObject {
public:

    Data<SofaSimulation::DataSofaSimulation> d_simulation;
    DataCallback c_callback;

    SofaGui()
    : d_simulation(initData(&d_simulation, "simulation","Simulation data"))
    , m_gui(NULL) {
        d_simulation.setOption(flow::DataOption::IN);

        c_callback.addInput(&d_simulation);
        c_callback.addCallback(std::bind(&SofaGui::createSofaWindow,this));

//        flow::helper::Scheduler::addSchedulingFunction(this,std::bind(&SofaGui::update,this,std::placeholders::_1),100);
    }

    virtual ~SofaGui() {
//        ros2::flow::helper::Scheduler::Scheduler::removeSchedulingFunction(this);
        if (m_gui) {
            m_gui->setScene(NULL);
            delete m_gui;
        }
    }

//    void update(double ) {
//        if (m_gui) m_gui->update();
//    }

    void createSofaWindow() {
        flow::qt::QtScheduler::qt_execute_async([=]() {
            sofa::simulation::Node::SPtr rootNode = d_simulation.getValue().getRoot();
            if (rootNode == NULL) return;

            if (m_gui == NULL) {
                m_gui = new sofa::gui::qt::RealGUI("qglviewer");
                m_gui->setScene(rootNode);
            }

            if (m_gui) m_gui->show();
        });
    }

private:
    sofa::gui::qt::RealGUI * m_gui;

};

}
