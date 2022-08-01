#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/gui/BaseGUI.h>
#include <sofa/gui/GUIManager.h>
//#include <QMainWindow>
#include <sofa/gui/qt/RealGUI.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/qt/QTScheduler.h>
#include <sofa/gui/qt/viewer/qgl/QtGLViewer.h>

namespace ros2::sofaplugin {


class myQtGLViewer : public sofa::gui::qt::viewer::qgl::QtGLViewer {
public:

    myQtGLViewer(QWidget* parent, const char* name, const unsigned int /*nbMSAASamples*/)
    : sofa::gui::qt::viewer::qgl::QtGLViewer(parent,name) {}

    void draw() override {
        sofa::simulation::Node* root = this->getScene();
        if (root == NULL) return;

        ros2::flow::helper::Scheduler::lock();
        sofa::simulation::getSimulation()->updateVisual( root );
        sofa::gui::qt::viewer::qgl::QtGLViewer::draw();
        ros2::flow::helper::Scheduler::unlock();
    }

    static const char* viewerName()  { return "myQGLViewer (QtGLViewer)"; }

    static const char* acceleratedName()  { return "&myQGLViewer (QtGLViewer)"; }

    static myQtGLViewer* create(myQtGLViewer*, sofa::gui::common::BaseViewerArgument& arg)
    {
        sofa::gui::common::BaseViewerArgument* pArg = &arg;
        sofa::gui::common::ViewerQtArgument* viewerArg = dynamic_cast<sofa::gui::common::ViewerQtArgument*>(pArg);
        return viewerArg ?
                new myQtGLViewer(viewerArg->getParentWidget(), viewerArg->getName().c_str(), viewerArg->getNbMSAASamples() ) :
                new myQtGLViewer(nullptr, pArg->getName().c_str(), pArg->getNbMSAASamples() )
                ;
    }
};

class MySofaGuiSync : public sofa::gui::qt::RealGUI {
public:

    MySofaGuiSync(const char * viewername) : sofa::gui::qt::RealGUI(viewername) {}

    virtual ~MySofaGuiSync() {
        this->setScene(NULL);
    }

    //don't do any sofa step !
    void step() override {
        ros2::flow::helper::Scheduler::lock();
        sofa::gui::qt::RealGUI::step();
        ros2::flow::helper::Scheduler::unlock();
    }

};

class SofaGui : public flow::BaseObject {
public:

    Data<SofaSimulation::DataSofaSimulation> d_simulation;
    Data<bool> d_hide;
    DataCallback c_callback;
    DataCallback c_hidecallback;

    SofaGui()
    : d_simulation(initData(&d_simulation, "simulation","Simulation data"))
    , d_hide(initData(&d_hide, false, "hide","Hide gui"))
    , m_gui(NULL) {
        d_simulation.setOption(flow::DataOption::IN);

        c_callback.addInput(&d_hide);
        c_callback.addCallback([=](){
            if(!m_gui) return;
            m_gui->setVisible(d_hide.getValue());
        });

        c_hidecallback.addInput(&d_simulation);
        c_hidecallback.addCallback(std::bind(&SofaGui::createSofaWindow,this));

//        flow::helper::Scheduler::addScheduler(this,std::bind(&SofaGui::update,this),200);
    }

    virtual ~SofaGui() {
//        ros2::flow::helper::Scheduler::Scheduler::removeScheduler(this);
        if (m_gui) delete m_gui;
    }

    void createSofaWindow() {
        if (m_gui == NULL) {
            flow::qt::QtScheduler::qt_execute_sync([=]() {
                sofa::simulation::Node::SPtr rootNode = d_simulation.getValue().getRoot();
                if (rootNode == NULL) return;

                m_gui = new MySofaGuiSync("myqglviewer");
                m_gui->show();
                m_gui->setupSurfaceFormat();



                if (m_gui->getViewer()->getScene() != rootNode)
                    m_gui->setScene(rootNode);

//                format.setSwapInterval(0); //Setting an interval value of 0 will turn the vertical refresh syncing off
            });
        }
    }

private:
    MySofaGuiSync * m_gui;
};

}
