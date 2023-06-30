#include <assist/sofa/task/SofaSimulationDrawer.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/sofa/gl/SofaSimulationViewer.h>

#include <assist/core/ObjectFactory.h>


namespace assist::sofaplugin
{

int SofaSimulationDrawerDrawerClass = core::RegisterObject("SofaSimulationDrawer")
	.add_task<SofaSimulationDrawer>();

int SofaSimulationDrawerDebugClass = assist::gl::VisualFactory::RegisterClass()
						   	.add_gl<SofaSimulationDrawer ,SofaSimulationViewer>();



}
