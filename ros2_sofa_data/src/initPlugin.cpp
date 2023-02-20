#include <ros2/flow/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <filesystem>
#include <sofa/helper/BackTrace.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <ros2/flow/helper/PluginRepository.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace ros2::sofaplugin {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
#ifdef SOFA_BUILD_DIR
    auto lib_path = std::filesystem::canonical(QUOTE(SOFA_BUILD_DIR));
    sofa::helper::system::PluginRepository.addFirstPath(lib_path);
#endif

#ifdef SOFA_SOURCE_DIR
    auto src_path = std::filesystem::canonical(QUOTE(SOFA_SOURCE_DIR));
    sofa::helper::system::DataRepository.addLastPath(src_path);
#endif

    sofa::simulation::graph::init();
//    sofa::component::initSofaBase();

//    sofa::helper::BackTrace::autodump();

    if (sofa::simulation::getSimulation() == NULL)
        sofa::simulation::setSimulation(new sofa::simulation::graph::DAGSimulation());

//#ifdef PLUGIN_SCENE_DIR
//    auto src_path = std::filesystem::canonical(QUOTE(PLUGIN_SCENE_DIR));
//    sofa::helper::system::DataRepository.addLastPath(src_path);
//    ros::flow
//#endif

//    return 0;

	std::filesystem::path filepathgl(ros2::flow::helper::PluginRepository::getPluginDirPath() + "/libros2_sofa_gl.so");
	std::filesystem::path filepath(ros2::flow::helper::PluginRepository::getPluginDirPath() + "/libros2_sofa_widget.so");

	if (!filepath.empty())
	{
		flow::helper::PluginRepository::load_plugin(filepath);

	}
	if (!filepathgl.empty())
	{
		flow::helper::PluginRepository::load_plugin(filepathgl);

	}

}

}

