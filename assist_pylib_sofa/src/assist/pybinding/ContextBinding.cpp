#include <assist/pylib/AssistPython.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::pylib::binding {

int bind_sofaroot = AssistPython::RegisterPyBinding()
.add<assist::core::BaseNode>("step", "step(count=1): advance a wrapped SOFA simulation by count time steps.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    auto * node=AssistPython::reinterpret_self<assist::core::BaseNode>(self);
    auto * root=dynamic_cast<sofaplugin::SofaRoot *>(node);
    if (!root) return AssistPython::returnError("The ASSIST node is not a SofaRoot");

    unsigned count=1;
    if (AssistPython::size(args)) {
        auto pargs=AssistPython::parseArguments<unsigned>(args);
        if (!pargs->isValid()) return AssistPython::returnError(pargs->error());
        count=*pargs->get<0>();
    }

    for (unsigned step=0;step<count;++step) root->step();
    return AssistPython::returnNone();
})
.add<assist::core::BaseNode>("getSofa", "Return the SOFA root node wrapped by a SofaRoot ASSIST node.",
[] (PyObject * self,PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    auto * node=AssistPython::reinterpret_self<assist::core::BaseNode>(self);
    auto * root=dynamic_cast<sofaplugin::SofaRoot *>(node);
    if (!root) return AssistPython::returnError("The ASSIST node is not a SofaRoot");
    return AssistPython::makePyPtr(root->getSofaObject());
})
.add<sofaplugin::SofaRoot>("step", "step(count=1): advance this SOFA simulation by count time steps without starting the ASSIST scheduler or a GUI.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    sofaplugin::SofaRoot * root = AssistPython::reinterpret_self<sofaplugin::SofaRoot>(self);
    if (!root) return AssistPython::returnError("The SOFA root is not initialized");

    unsigned count=1;
    if (AssistPython::size(args)) {
        auto pargs=AssistPython::parseArguments<unsigned>(args);
        if (!pargs->isValid()) return AssistPython::returnError(pargs->error());
        count=*pargs->get<0>();
    }

    for (unsigned step=0;step<count;++step) root->step();
    return AssistPython::returnNone();
})
.add<sofaplugin::SofaRoot>("getSofa", "Return the SOFA root node wrapped by this ASSIST component.",
[] (PyObject * self,PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    sofaplugin::SofaRoot * root = AssistPython::reinterpret_self<sofaplugin::SofaRoot>(self);

    return AssistPython::makePyPtr(root->getSofaObject());
});

}
