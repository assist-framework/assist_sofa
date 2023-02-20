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

	std::filesystem::path filepath(ros2::flow::helper::PluginRepository::getPluginDirPath() + "/libros2_sofa_data.so");

	if (filepath.empty()) return;

	flow::helper::PluginRepository::load_plugin(filepath);
}

}

