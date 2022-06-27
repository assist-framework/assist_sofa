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

class MySofaGuiSync : public sofa::gui::qt::RealGUI {
public:

    MySofaGuiSync(const char * viewername) : sofa::gui::qt::RealGUI(viewername) {}

    void paintEvent(QPaintEvent * ev) override {
        ros2::flow::helper::Scheduler::lock();
        sofa::gui::qt::RealGUI::paintEvent(ev);
        ros2::flow::helper::Scheduler::unlock();
    }

    void step() override {
        ros2::flow::helper::Scheduler::lock();
        sofa::gui::qt::RealGUI::step();
        ros2::flow::helper::Scheduler::unlock();
    }
};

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

        flow::helper::Scheduler::addScheduler(this,std::bind(&SofaGui::update,this),200);
    }

    virtual ~SofaGui() {
        ros2::flow::helper::Scheduler::Scheduler::removeScheduler(this);
        if (m_gui) {
            m_gui->setScene(NULL);
            delete m_gui;
        }
    }

    void update() {
        if (m_gui) m_gui->update();
    }

    void createSofaWindow() {
        flow::qt::QtScheduler::qt_execute_async([=]() {
            sofa::simulation::Node::SPtr rootNode = d_simulation.getValue().getRoot();
            if (rootNode == NULL) return;

            if (m_gui == NULL) {
                m_gui = new MySofaGuiSync("qglviewer");
                m_gui->setScene(rootNode);
            }

            if (m_gui) m_gui->show();
        });
    }

private:
    MySofaGuiSync * m_gui;
};

}
