#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/vector.h>
#include <assist/pylib/AssistPython.h>
#include <assist/pylib/BlenderBackend.h>
#include <assist/blender/BlenderHandler.h>
#include <assist/sofaplugin/SofaAnimate.h>
#include <assist/sofa/MouseForceField.h>

namespace assist::blender {

class BlenderSofaHandler : public BlenderHandler {
public:

    BlenderSofaHandler() : m_prev_click(false) {}

    void update_handler(PyObject * bpy) {
        auto root = getRoot();
        if(root==NULL) return;

        sofaplugin::MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<sofaplugin::MouseSofaInteraction>().lock();

        BlenderIO & m_blender_io = BlenderBackend::getBlenderBackend()->getIO();
        if (! m_blender_io.keys[ImGuiKey_LeftAlt]) {
            m_prev_click = false;
            interaction->removeFromSofa();
            return;
        }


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
                getOpenglMatrices(area);

                int x = m_blender_io.MousePos[0] - m_viewport[0];
                int y = m_viewport[3] - (m_blender_io.MousePos[1] - m_viewport[1]);
//                bool mousOnScreen = (x>0) && (x<m_viewport[0]+m_viewport[2] )&& (y>0) && (y<m_viewport[3]);

                sofaplugin::MouseSofaInteraction::SPtr interaction = getRoot()->internalData().get_or_create<sofaplugin::MouseSofaInteraction>().lock();

                if (m_blender_io.keys[ImGuiKey_LeftAlt] && m_blender_io.MouseDown[0]) {
//                    m_blender_io.capture_mouse = mousOnScreen;

                    if (m_prev_click == false) interaction->findFF();

                    interaction->update_picking_org(x, y,m_viewport[2],m_viewport[3],m_modelview,m_projection);

                    if (m_prev_click == false) interaction->add_picking_to_sofa();

                    if (interaction->hasPickedState()) m_blender_io.capture_mouse = "CROSSHAIR";
                } else {
                    interaction->removeFromSofa();
                }

                m_prev_click = m_blender_io.MouseDown[0];
            }

            Py_XDECREF(area);
        }

        //No area console visible
        Py_XDECREF(iter);
    }

    void stop(PyObject * /*bpy*/) {}

    void init(PyObject * bpy) override {
        if (bpy == NULL) return;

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




        /*
        python::AssistPython::RegisterCommand()
        .add<BlenderSofaHandler>("redraw_assist", "Get an object from the graph",
        [] (PyObject * self, PyObject * ,PyObject * ) -> PyObject * {
            BlenderSofaHandler * handler = python::AssistPython::reinterpret_self<BlenderSofaHandler>(self);
            handler->handler();
            return python::AssistPython::returnNone();
        });

        PyObject * bpy_types = PyObject_GetAttrString(bpy, "types");
        PyObject * bpy_types_SpaceConsole = PyObject_GetAttrString(bpy_types, "SpaceView3D");

        PyObject * m_this_handler = python::AssistPython::makePyPtr(this);
        PyObject * redraw_assist_func = PyObject_GetAttrString(m_this_handler, "redraw_assist");
//        Py_INCREF(m_this_handler);

        PyObject * m_handler_param = PyTuple_New(0);
//        Py_INCREF(m_handler_param);

        PyObject * m_handler_blender = PyObject_CallMethod(bpy_types_SpaceConsole, "draw_handler_add", "OOss", redraw_assist_func, m_handler_param, "WINDOW", "POST_VIEW");
//        Py_INCREF(m_handler_blender);

        Py_XDECREF(bpy_types);
        Py_XDECREF(bpy_types_SpaceConsole);
        Py_XDECREF(redraw_assist_func);
        */
    }

    void getMatrix(PyObject * pymat,double * mat) {
        PyObject * iter_matrix = PyObject_GetIter(pymat);
        for (unsigned j=0;j<4;j++) {
            PyObject * line = PyIter_Next(iter_matrix);

            PyObject * iter_matrix_line = PyObject_GetIter(line);
            for (unsigned i=0;i<4;i++) {
                PyObject * line_iter = PyIter_Next(iter_matrix_line);
                mat[i*4 + j] = PyFloat_AsDouble(line_iter);
                Py_XDECREF(line_iter);
            }
            Py_XDECREF(iter_matrix_line);
            Py_XDECREF(line);
        }
        Py_XDECREF(iter_matrix);
    }

    void getOpenglMatrices(PyObject * area) {
        PyObject * width = PyObject_GetAttrString(area, "width");
        PyObject * height = PyObject_GetAttrString(area, "height");
        PyObject * area_x = PyObject_GetAttrString(area, "x");
        PyObject * area_y = PyObject_GetAttrString(area, "y");

        python::AssistPythonType::getPy<int>(m_viewport[0],area_x);
        python::AssistPythonType::getPy<int>(m_viewport[1],area_y);
        python::AssistPythonType::getPy<int>(m_viewport[2],width);
        python::AssistPythonType::getPy<int>(m_viewport[3],height);

        PyObject * area_spaces = PyObject_GetAttrString(area, "spaces");

        PyObject * iter = PyObject_GetIter(area_spaces);
        PyObject * iter_first = PyIter_Next(iter);
        PyObject * region_3d = PyObject_GetAttrString(iter_first, "region_3d");

//        PyObject * res = PyObject_GetItem(area_spaces,0);

//        PyObject * perspective_matrix = PyObject_GetAttrString(region_3d, "perspective_matrix");
        PyObject * view_matrix = PyObject_GetAttrString(region_3d, "view_matrix");
        PyObject * projection_matrix = PyObject_GetAttrString(region_3d, "window_matrix");

        getMatrix(view_matrix,m_modelview.data());
        getMatrix(projection_matrix,m_projection.data());

//        Py_XDECREF(perspective_matrix);
        Py_XDECREF(projection_matrix);
        Py_XDECREF(view_matrix);

        Py_XDECREF(iter);
        Py_XDECREF(iter_first);
        Py_XDECREF(area_spaces);

        Py_XDECREF(width);
        Py_XDECREF(height);
        Py_XDECREF(area_x);
        Py_XDECREF(area_y);
    }

    core::DataNode<sofaplugin::SofaRoot>::SPtr getRoot() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            if (core::DataNode<sofaplugin::SofaRoot>::SPtr root = std::dynamic_pointer_cast<core::DataNode<sofaplugin::SofaRoot>>(*it)) {
                return root;
            }
        }
        return NULL;
    }

    /*
    void handler() {
//        std::cout << "HOHO" << std::endl;
//        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

//        glDisable(GL_DEPTH_TEST);
//        glDisable(GL_CULL_FACE);

//        glMatrixMode(GL_TEXTURE);
//        glLoadIdentity();

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMultMatrixd(m_projection.data());

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glMultMatrixd(m_modelview.data());


        glBegin(GL_QUADS);                // Begin drawing the color cube with 6 quads
                                          // Top face (y = 1.0f)
                                          // Define vertices in counter-clockwise (CCW) order with normal pointing out
        glColor3f(0.0f, 1.0f, 0.0f);     // Green
        glVertex3f(1.0f, 1.0f, -1.0f);
        glVertex3f(-1.0f, 1.0f, -1.0f);
        glVertex3f(-1.0f, 1.0f, 1.0f);
        glVertex3f(1.0f, 1.0f, 1.0f);

        // Bottom face (y = -1.0f)
        glColor3f(1.0f, 0.5f, 0.0f);     // Orange
        glVertex3f(1.0f, -1.0f, 1.0f);
        glVertex3f(-1.0f, -1.0f, 1.0f);
        glVertex3f(-1.0f, -1.0f, -1.0f);
        glVertex3f(1.0f, -1.0f, -1.0f);

        // Front face  (z = 1.0f)
        glColor3f(1.0f, 0.0f, 0.0f);     // Red
        glVertex3f(1.0f, 1.0f, 1.0f);
        glVertex3f(-1.0f, 1.0f, 1.0f);
        glVertex3f(-1.0f, -1.0f, 1.0f);
        glVertex3f(1.0f, -1.0f, 1.0f);

        // Back face (z = -1.0f)
        glColor3f(1.0f, 1.0f, 0.0f);     // Yellow
        glVertex3f(1.0f, -1.0f, -1.0f);
        glVertex3f(-1.0f, -1.0f, -1.0f);
        glVertex3f(-1.0f, 1.0f, -1.0f);
        glVertex3f(1.0f, 1.0f, -1.0f);

        // Left face (x = -1.0f)
        glColor3f(0.0f, 0.0f, 1.0f);     // Blue
        glVertex3f(-1.0f, 1.0f, 1.0f);
        glVertex3f(-1.0f, 1.0f, -1.0f);
        glVertex3f(-1.0f, -1.0f, -1.0f);
        glVertex3f(-1.0f, -1.0f, 1.0f);

        // Right face (x = 1.0f)
        glColor3f(1.0f, 0.0f, 1.0f);     // Magenta
        glVertex3f(1.0f, 1.0f, -1.0f);
        glVertex3f(1.0f, 1.0f, 1.0f);
        glVertex3f(1.0f, -1.0f, 1.0f);
        glVertex3f(1.0f, -1.0f, -1.0f);
        glEnd();  // End of drawing color-cube
    }
    */

private:
    bool m_prev_click;

    Mat4x4d m_projection;
    Mat4x4d m_modelview;
    GLint m_viewport[4];
};

}
