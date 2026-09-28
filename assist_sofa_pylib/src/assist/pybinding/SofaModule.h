#pragma once

#include <assist/pylib/AssistPython.h>

namespace assist::pylib {

class SofaModule {
public:

    static PyObject * get_sofa_root(PyObject * self,PyObject * args);
    static PyObject * get_data_value(PyObject * self,PyObject * args);
    static PyObject * step(PyObject * self,PyObject * args);
    static PyObject * init(PyObject * self,PyObject * args);

    static PyModuleDef * getModule() {
        static PyMethodDef libassist_pybinding_sofa_Methods[] = {
            {"get_sofa_root",get_sofa_root,METH_VARARGS,"get_sofa_root(path): return the SOFA node wrapped by an ASSIST SofaRoot."},
            {"get_data_value",get_data_value,METH_VARARGS,"get_data_value(root, node, object, data): return a SOFA data value as text."},
            {"step",step,METH_VARARGS,"step(path[, count]): advance an ASSIST SofaRoot without a GUI."},
            {"init",init,METH_VARARGS,"init(path): initialize a SOFA root without SofaPython3."},
            {NULL, NULL, 0, NULL}        /* Sentinel */
        };

        static struct PyModuleDef libassist_pybinding_sofa_Module = {
            PyModuleDef_HEAD_INIT,
            "libassist_sofa_pylib",   /* name of module */
            NULL, /* module documentation, may be NULL */
            -1,       /* size of per-interpreter state of the module,
                         or -1 if the module keeps state in global variables. */
            libassist_pybinding_sofa_Methods,
            NULL,
            NULL,
            NULL,
            NULL
        };


        return &libassist_pybinding_sofa_Module;
    }

};

}
