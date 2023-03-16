#include <ros2/sofaplugin/gl/SofaSimulationViewer.h>
#include <ros2/flow/gl/visual/VisualFactory.h>

namespace ros2::sofaplugin::gl {

int SofaSimulationViewerClass = flow::gl::VisualFactory::RegisterClass()
.add<DataSofaSimulation,SofaSimulationViewer>();

}

