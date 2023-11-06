#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/BlenderModule.h>

namespace assist::python {


static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

}

}
