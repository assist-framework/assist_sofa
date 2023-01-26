#include <chrono>
#include <mutex>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/helper/PluginRepository.h>
namespace ros2::sofaplugin {



static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    std::filesystem::path filepath(ros2::flow::helper::PluginRepository::getPluginDirPath() + "/libros2_sofa_data.so");

    if (filepath.empty()) return;

    flow::helper::PluginRepository::load_plugin(filepath);
}

}
