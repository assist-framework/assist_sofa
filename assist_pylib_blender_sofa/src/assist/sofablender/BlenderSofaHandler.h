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

    void update_handler(PyObject * bpy) {
        if (! BlenderBackend::getBlenderBackend()->getIO().keys[ImGuiKey_LeftAlt]) return;

        PyObject * context = PyObject_GetAttrString(bpy, "context");
        PyObject * screen = PyObject_GetAttrString(context, "screen");
        PyObject * areas = PyObject_GetAttrString(screen, "areas");

        PyObject * iter = PyObject_GetIter(areas);

        Py_XDECREF(context);
        Py_XDECREF(screen);
        Py_XDECREF(areas);

        while (PyObject * area = PyIter_Next(iter)) {
            if (area == NULL) continue;

            PyObject * pytype = PyObject_GetAttrString(area, "type");

            std::string type;
            python::AssistPythonType::getPy<std::string>(type,pytype);
            Py_XDECREF(pytype);

            if (type == std::string("VIEW_3D")) {
                PyObject * width = PyObject_GetAttrString(area, "width");
                PyObject * height = PyObject_GetAttrString(area, "height");
                PyObject * area_x = PyObject_GetAttrString(area, "x");
                PyObject * area_y = PyObject_GetAttrString(area, "y");

                int AreaSize[2];
                int AreaPos[2];
                python::AssistPythonType::getPy<int>(AreaSize[0],width);
                python::AssistPythonType::getPy<int>(AreaSize[1],height);
                python::AssistPythonType::getPy<int>(AreaPos[0],area_x);
                python::AssistPythonType::getPy<int>(AreaPos[1],area_y);

                BlenderIO & m_blender_io = BlenderBackend::getBlenderBackend()->getIO();
                int x = m_blender_io.MousePos[0] - AreaPos[0];
                int y = AreaSize[1] - (m_blender_io.MousePos[1] - AreaPos[1]);
                m_blender_io.capture_mouse |= (x>0) && (x<AreaPos[0]+AreaSize[0] )&& (y>0) && (y<AreaSize[1]);

                Py_XDECREF(width);
                Py_XDECREF(height);
                Py_XDECREF(area_x);
                Py_XDECREF(area_y);

//                PyObject * res = PyObject_CallMethod(area, "tag_redraw", NULL);
//                Py_XDECREF(res);

//                Py_XDECREF(iter);
//                return;
            }

            Py_XDECREF(area);
        }

    //    std::cout << "CONSOLE NOT VISIBLE" << std::endl;

        //No area console visible
        Py_XDECREF(iter);
    }

    void stop(PyObject * /*bpy*/) {}

    void init(PyObject * /*bpy*/) override {
        BlenderBackend::add_menu("Animate",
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

        BlenderBackend::add_menu("Stop",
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

        BlenderBackend::add_menu("Step",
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
