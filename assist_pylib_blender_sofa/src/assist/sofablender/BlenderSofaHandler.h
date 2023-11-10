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



namespace assist::blender {

class BlenderSofaHandler : public BlenderHandler {
public:

    BlenderSofaHandler()
    : m_area(NULL)
    , m_handler_blender(NULL)
    , m_handler_param(NULL)
    , m_this_handler(NULL) {}


    void update_handler(PyObject * bpy) {
        if (! BlenderBackend::getBlenderBackend()->getIO().keys[ImGuiKey_LeftAlt]) {
            if (m_area) Py_XDECREF(m_area);
            m_area = NULL;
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
                m_area = area;

                PyObject * width = PyObject_GetAttrString(m_area, "width");
                PyObject * height = PyObject_GetAttrString(m_area, "height");
                PyObject * area_x = PyObject_GetAttrString(m_area, "x");
                PyObject * area_y = PyObject_GetAttrString(m_area, "y");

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

                Py_XDECREF(iter);
                return;
            }

            Py_XDECREF(area);
        }

        std::cout << "NOT VIEW 3D" << std::endl;

        //No area console visible
        Py_XDECREF(iter);
        if (m_area) Py_XDECREF(m_area);
        m_area = NULL;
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


        python::AssistPython::RegisterCommand()
        .add<BlenderSofaHandler>("post_drawgl", "Get an object from the graph",
        [] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            BlenderSofaHandler * handler = python::AssistPython::reinterpret_self<BlenderSofaHandler>(self);
            handler->post_drawgl();
            return python::AssistPython::returnNone();
        });

        PyObject * bpy_types = PyObject_GetAttrString(bpy, "types");
        PyObject * bpy_types_SpaceView3D = PyObject_GetAttrString(bpy_types, "SpaceView3D");

        m_this_handler = python::AssistPython::makePyPtr(this);
        PyObject * redraw_func = PyObject_GetAttrString(m_this_handler, "post_drawgl");
        Py_INCREF(m_this_handler);

        m_handler_param = PyTuple_New(0);
        Py_INCREF(m_handler_param);

        m_handler_blender = PyObject_CallMethod(bpy_types_SpaceView3D, "draw_handler_add", "OOss", redraw_func, m_handler_param, "WINDOW", "PRE_VIEW");
        Py_INCREF(m_handler_blender);

        Py_XDECREF(bpy_types);
        Py_XDECREF(bpy_types_SpaceView3D);
    }

    void post_drawgl() {
        if (m_area == NULL) return;

        PyObject * area_spaces = PyObject_GetAttrString(m_area, "spaces");

        PyObject * iter = PyObject_GetIter(area_spaces);
        PyObject * iter_first = PyIter_Next(iter);
        PyObject * region_3d = PyObject_GetAttrString(iter_first, "region_3d");

//        PyObject * res = PyObject_GetItem(area_spaces,0);

        PyObject * perspective_matrix = PyObject_GetAttrString(region_3d, "perspective_matrix");
        PyObject * view_matrix = PyObject_GetAttrString(region_3d, "view_matrix");
        PyObject * window_matrix = PyObject_GetAttrString(region_3d, "window_matrix");

        PyObject * iter_matrix = PyObject_GetIter(perspective_matrix);
        for (unsigned j=0;j<4;j++) {
            PyObject * line = PyIter_Next(iter_matrix);

            PyObject * iter_matrix_line = PyObject_GetIter(line);
            for (unsigned i=0;i<4;i++) {
                PyObject * line_iter = PyIter_Next(iter_matrix_line);
                std::cout << PyFloat_AsDouble(line_iter);
                Py_XDECREF(line_iter);
            }
            Py_XDECREF(iter_matrix_line);
            std::cout << std::endl;

            Py_XDECREF(line);
        }
        Py_XDECREF(iter_matrix);

        Py_XDECREF(perspective_matrix);
        Py_XDECREF(view_matrix);
        Py_XDECREF(window_matrix);

        Py_XDECREF(iter);
        Py_XDECREF(iter_first);
        Py_XDECREF(area_spaces);

//        double clear_color[4] = {0, 0, 0, 1.00f};
//        glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);
//        glClear(GL_COLOR_BUFFER_BIT);

//        assist::core::Mat<4,4,float>  m;
//        glGetFloatv(GL_MODELVIEW_MATRIX, m.data());
//        std::cout << m << std::endl;

//        for area in bpy.context.screen.areas:
//                    if area.type == 'VIEW_3D' :
//                        print(area.spaces[0].region_3d.perspective_matrix)
//                        #print(area.spaces[0].region_3d.view_matrix)
//                        #print(area.spaces[0].region_3d.window_matrix)
//                        sys.stdout.flush()

//        void update_picking_org(int x, int y) {
//            double * viewmatrix = getContext()->getCamera()->getModelViewMatrix();
//            double * projmatrix = getContext()->getCamera()->getProjectionMatrix();
//            GLint * viewport = getContext()->getCamera()->getViewPort();

//            double obj_x = 0, obj_y = 0, obj_z = 0;
//            gluUnProject(x, viewport[3]-y, 0, viewmatrix, projmatrix, viewport, &obj_x, &obj_y, &obj_z);

//            m_picked_origin = sofa::type::Vec3d(getContext()->getCamera()->getPosition().data());
//            m_picked_dir = sofa::type::Vec3d(obj_x, obj_y, obj_z) - m_picked_origin;
//            m_picked_dir.normalize();
//        }

    }

private:
    PyObject * m_area;
    PyObject * m_handler_blender;
    PyObject * m_handler_param;
    PyObject * m_this_handler;

};

}
