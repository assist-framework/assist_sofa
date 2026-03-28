#include <assist/pylib/AssistPython.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::pylib::binding {

int bind_sofaroot = AssistPython::RegisterPyBinding()
.add<sofa::simulation::Node>("getSofa", "Get Sofa pyhton object",
[] (PyObject * self,PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    sofaplugin::SofaRoot * root = AssistPython::reinterpret_self<sofaplugin::SofaRoot>(self);

    return AssistPython::makePyPtr(root->getSofaObject());
});

}
