#include <chrono>
#include <mutex>
#include <assist/core/helper/Scheduler.h>
#include <filesystem>
#include <assist/core/helper/PluginRepository.h>


namespace assist::sofaplugin {



static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    std::filesystem::path filepath(assist::core::helper::PluginRepository::getPluginDirPath() + "/libros2_sofa_data.so");

    if (filepath.empty()) return;

    core::helper::PluginRepository::load_plugin(filepath);
}

}
