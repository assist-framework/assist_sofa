#pragma once


#include <sofa/gui/qt/RealGUI.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/sofaplugin/SofaSimulation.h>

#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/qt/QTScheduler.h>
#include <sofa/gui/qt/viewer/qgl/QtGLViewer.h>
#include <sofa/simulation/graph/DAGNode.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <sofa/gui/qt/QSofaStatWidget.h>
#include <sofa/core/visual/VisualLoop.h>
#include <sofa/simulation/DefaultVisualManagerLoop.h>
#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/gl/DrawToolGL.h>
#include <GL/gl.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <ros2/flow/helper/Scheduler.h>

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

    MySofaGuiSync(const char * viewername, std::function<void()> f)
    : sofa::gui::qt::RealGUI(viewername)
    , m_onQuit(f) {
//        m_visual=sofa::core::objectmodel::New<sofa::simulation::DefaultVisualManagerLoop>();

    }

    virtual ~MySofaGuiSync() {
        this->setScene(NULL);
    }

    //don't do any sofa step !
    void step() override {
        ros2::flow::helper::Scheduler::lock();
        sofa::gui::qt::RealGUI::step();
        ros2::flow::helper::Scheduler::unlock();
    }

    void closeEvent(QCloseEvent *event) {
//        setupRoot(NULL);
        m_onQuit();
        event->accept();
    }

//    void unloadRoot() {
//        auto unloadingRoot = sofa::core::objectmodel::New<sofa::simulation::graph::DAGNode>();

//        setupRoot(unloadingRoot);
////        getViewer()->setScene(rootNode);
////        simulationGraph->setRoot(rootNode.get());
////        getViewer()->load();
////        getViewer()->resetView();
////        createDisplayFlags(rootNode);
//    }

    void setupRoot(sofa::simulation::Node::SPtr rootNode) {
        if (rootNode == NULL) {
//            setScene(sofa::core::objectmodel::New<sofa::simulation::graph::DAGNode>());
            auto unloadingRoot = sofa::core::objectmodel::New<sofa::simulation::graph::DAGNode>();
            setupRoot(unloadingRoot);
            return;
        }

        if (mSimulation == rootNode) return;

        if (mSimulation!=NULL && simulationGraph!=NULL) {
            mSimulation->removeListener(simulationGraph->getListener());
        }

//        getViewer()->setScene(rootNode);
//        simulationGraph->setRoot(rootNode.get());
////        getViewer()->load();
//        getViewer()->resetView();
//        createDisplayFlags(rootNode);
//        statWidget->CreateStats(rootNode.get());
//        rootNode->addObject(m_visual);

//        m_visual->initStep(sofa::core::ExecParams::defaultInstance());
        setScene(rootNode);


//        sofa::simulation::SimulationInitTexturesDoneEvent endInit;
//        sofa::simulation::PropagateEventVisitor pe {sofa::core::execparams::defaultInstance(), &endInit};
//        rootNode->execute(pe);
//                auto root = simu->getRoot();
//                if (root == NULL) return;

//        mSimulation->init(sofa::core::ExecParams::defaultInstance());
//        mSimulation->initTextures(rootNode.get());


        update();
//            m_gui->mSimulation=rootNode;
//            m_gui->statWidget->CreateStats(rootNode.get());
//        rootNode->removeListener(simulationGraph->getListener());
    }

private:
    std::function<void()> m_onQuit;
//    sofa::core::visual::VisualLoop::SPtr m_visual;
//    sofa::simulation::DefaultVisualManagerLoop::SPtr m_visual;
};

class SofaGui : public flow::BaseObject {
public:

    Data<SofaSimulation::DataSofaSimulation> d_simulation;
    DataCallback c_callback;

    SofaGui()
    : d_simulation(initData(&d_simulation, "simulation","Simulation data"))
    , m_gui(NULL) {
        d_simulation.setOption(flow::DataOption::IN);

        flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_gui = new MySofaGuiSync("myqglviewer",std::bind(&SofaGui::onClose,this));
            m_gui->setupSurfaceFormat();
            m_gui->show();
        });

        c_callback.addInput(&d_simulation);
        c_callback.addCallback(std::bind(&SofaGui::createSofaWindow,this));


    }

    virtual ~SofaGui() {
        deleteGui();
    }

    void deleteGui() {
        if (m_gui) {
            flow::qt::QtScheduler::qt_execute_sync([=]() {
                m_gui->setupRoot(NULL);
                delete m_gui;
                m_gui = NULL;
            });
        }
    }

    void onClose() {
//        flow::helper::Scheduler::executeAsync([=](){
            delete this;
//        });
    }

    void createSofaWindow() {
        if (! d_simulation.isLinked()) d_simulation.beginEdit()->setRoot(NULL);

        flow::qt::QtScheduler::qt_execute_sync([=]() {
            sofa::simulation::Node::SPtr rootNode = d_simulation.getValue().getRoot();
            m_gui->setupRoot(rootNode);
        });
    }

    void update() {
        if (m_gui) m_gui->update();
    }

    void reset() {
        flow::qt::QtScheduler::qt_execute_sync([=]() {
            if (m_gui)
                m_gui->resetScene();
        });
    }

private:
    MySofaGuiSync * m_gui;



};

}
