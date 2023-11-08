#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/BlenderModule.h>
#include <assist/pylib/BlenderBackend.h>
#include <assist/sofaplugin/SofaAnimate.h>

namespace assist::python {

//static int s_sofa_plugin;

static PyObject * animate_menu(PyObject * /*self*/, PyObject * /*args*/,PyObject * /*kwds*/) {

    core::helper::Scheduler::executeLater([](){
        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if (std::shared_ptr<sofaplugin::SofaAnimate> root = std::dynamic_pointer_cast<sofaplugin::SofaAnimate>(*it)) {
                root->animate();
            }
        }
    });
    return python::AssistPython::returnNone();
}

static PyObject * stop_menu(PyObject * /*self*/, PyObject * /*args*/,PyObject * /*kwds*/) {
    core::helper::Scheduler::executeLater([](){
        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if (std::shared_ptr<sofaplugin::SofaAnimate> root = std::dynamic_pointer_cast<sofaplugin::SofaAnimate>(*it)) {
                root->stop();
            }
        }
    });
    return python::AssistPython::returnNone();
}

static PyObject * step_menu(PyObject * /*self*/, PyObject * /*args*/,PyObject * /*kwds*/) {
    core::helper::Scheduler::executeLater([](){
        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            if (std::shared_ptr<sofaplugin::SofaAnimate> root = std::dynamic_pointer_cast<sofaplugin::SofaAnimate>(*it)) {
                root->step();
            }
        }
    });
    return python::AssistPython::returnNone();
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
//    AssistPython::init();

    assist::blender::BlenderBackend::getBlenderBackend()->add_menu("Animate",&animate_menu);
    assist::blender::BlenderBackend::getBlenderBackend()->add_menu("Stop",&stop_menu);
    assist::blender::BlenderBackend::getBlenderBackend()->add_menu("Step",&step_menu);
}

}
