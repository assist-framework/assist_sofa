#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/BlenderModule.h>

namespace assist::python {


PyMODINIT_FUNC PyInit_libassist_pylib_blender(void) {
    static PyObject* m_assistObject = NULL;
    if (m_assistObject == NULL) m_assistObject = PyModule_Create(PyModule_blender::getModule());
    return m_assistObject;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
//    std::filesystem::path filepath(assist::core::helper::PluginRepository::getPluginDirPath() + "/libassist_pylib_imgui.so");

//    if (filepath.empty()) return;

//    core::helper::PluginRepository::load_plugin(filepath);

    assist::core::helper::PluginRepository::auto_load();
}

}
