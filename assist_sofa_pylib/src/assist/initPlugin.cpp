#include <assist/pylib/AssistPython.h>

#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pybinding/SofaModule.h>

namespace assist::pylib {

PyMODINIT_FUNC PyInit_libassist_pylib_sofa(void) {
    static PyObject* m_assistObject = NULL;
    if (m_assistObject == NULL) m_assistObject = PyModule_Create(SofaModule::getModule());
    return m_assistObject;
}


static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    // AssistPythonModule::initModule();
    AssistPythonModule::make_module_available(PyInit_libassist_pylib_sofa());
}

}
