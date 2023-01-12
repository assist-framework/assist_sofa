#include <ros2/flow/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <SofaSimulationGraph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <filesystem>
#include <sofa/helper/BackTrace.h>
#include <SofaSimulationGraph/DAGSimulation.h>
#include <ros2/flow/helper/PluginRepository.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace ros2::sofaplugin {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {


}

}

