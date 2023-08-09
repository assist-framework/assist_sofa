#pragma once

#include <assist/pylib/AssistPython.h>

namespace assist::python {

class SofaModule {
public:

//    static PyObject * new_vec_d(PyObject */*self*/, PyObject */*args*/);

    static PyModuleDef * getModule() {
        static PyMethodDef libassist_pybinding_sofa_Methods[] = {
            {NULL, NULL, 0, NULL}        /* Sentinel */
        };

        static struct PyModuleDef libassist_pybinding_sofa_Module = {
            PyModuleDef_HEAD_INIT,
            "libassist_pybinding_sofa",   /* name of module */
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
