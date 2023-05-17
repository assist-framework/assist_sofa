#include <assist/sofa/gl/SofaSimulationViewer.h>
#include <assist/gl/visual/VisualFactory.h>

namespace assist::sofaplugin {

int SofaSimulationViewerClass = gl::VisualFactory::RegisterClass()
.add<core::BaseTDataContainer<DataSofaSimulation>,SofaSimulationViewer>();

}

