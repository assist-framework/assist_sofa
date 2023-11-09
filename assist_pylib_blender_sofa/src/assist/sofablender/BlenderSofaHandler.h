#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/vector.h>
#include <assist/pylib/AssistPython.h>
#include <assist/pylib/BlenderBackend.h>
#include <assist/blender/BlenderHandler.h>
#include <assist/sofaplugin/SofaAnimate.h>


namespace assist::blender {

class BlenderSofaHandler : public BlenderHandler {
public:

    BlenderSofaHandler(){
//        assist::blender::BlenderBackend::getBlenderBackend()->add_menu("Animate",&animate_menu);
//        assist::blender::BlenderBackend::getBlenderBackend()->add_menu("Stop",&stop_menu);
//        assist::blender::BlenderBackend::getBlenderBackend()->add_menu("Step",&step_menu);
    }

    virtual void update_handler(PyObject * /*bpy*/) {}

    virtual void get_menu_functions(std::vector<BlenderMenuFunction> & menu) {
        menu.push_back(BlenderMenuFunction("Animate","Animate"));
        menu.push_back(BlenderMenuFunction("Stop","Stop"));
        menu.push_back(BlenderMenuFunction("Step","Step"));
    }

    virtual void stop(PyObject * /*bpy*/) {}

    virtual void init(PyObject * /*bpy*/) override {

        python::AssistPython::RegisterCommand()
        .add<blender::BlenderBackend>("Animate", "Get an object from the graph",
        [] (PyObject * /*self*/, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            core::helper::Scheduler::executeLater([](){
                for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
                    if (std::shared_ptr<sofaplugin::SofaAnimate> root = std::dynamic_pointer_cast<sofaplugin::SofaAnimate>(*it)) {
                        root->animate();
                    }
                }
            });
            return python::AssistPython::returnNone();
        });

        python::AssistPython::RegisterCommand()
        .add<blender::BlenderBackend>("Stop", "Get an object from the graph",
        [] (PyObject * /*self*/, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            core::helper::Scheduler::executeLater([](){
                for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
                    if (std::shared_ptr<sofaplugin::SofaAnimate> root = std::dynamic_pointer_cast<sofaplugin::SofaAnimate>(*it)) {
                        root->stop();
                    }
                }
            });
            return python::AssistPython::returnNone();
        });

        python::AssistPython::RegisterCommand()
        .add<blender::BlenderBackend>("Step", "Get an object from the graph",
        [] (PyObject * /*self*/, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            core::helper::Scheduler::executeLater([](){
                for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
                    if (std::shared_ptr<sofaplugin::SofaAnimate> root = std::dynamic_pointer_cast<sofaplugin::SofaAnimate>(*it)) {
                        root->step();
                    }
                }
            });
            return python::AssistPython::returnNone();
        });
    }

};

}
