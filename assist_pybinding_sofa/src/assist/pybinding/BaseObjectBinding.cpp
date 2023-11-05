#include <assist/core/Context.h>
#include <assist/pylib/AssistPython.h>
#include <assist/sofaplugin/SofaSimulation.h>

//////////////////////////////////////////////////////
/////Evil hack to access private members            //
/////Redefine all the private members as public !!! //
//////////////////////////////////////////////////////
//#define private public
//#define protected public

#include <sofa/core/objectmodel/BaseObject.h>

//#undef protected
//#undef private


namespace assist::python::binding {

int bind_baseObject = AssistPython::RegisterCommand()
.add<sofa::core::objectmodel::BaseObject>("reinit", "Reinit an object",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");

    AssistPython::reinterpret_self<sofa::core::objectmodel::BaseObject>(self)->reinit();

    return AssistPython::returnNone();
})

.add<sofa::core::objectmodel::BaseObject>("init", "Reinit an object",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
    AssistPython::reinterpret_self<sofa::core::objectmodel::BaseObject>(self)->init();
    return AssistPython::returnNone();
})

.add<sofa::core::objectmodel::BaseObject>("handle_topologyChange", "Reinit an object",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
    AssistPython::reinterpret_self<sofa::core::objectmodel::BaseObject>(self)->handleTopologyChange();
    return AssistPython::returnNone();
})

.add<sofa::core::objectmodel::BaseObject>("update_internal", "Reinit an object",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
    AssistPython::reinterpret_self<sofa::core::objectmodel::BaseObject>(self)->updateInternal();
    return AssistPython::returnNone();
})

.add<sofa::core::objectmodel::BaseObject>("get_data", "Get a data of the component",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    auto pargs = AssistPython::parseArguments<std::string>(args);
    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

    const std::string & name = *pargs->get<0>();

    sofa::core::objectmodel::BaseObject * obj = AssistPython::reinterpret_self<sofa::core::objectmodel::BaseObject>(self);
    for (auto it=obj->getDataFields().cbegin();it != obj->getDataFields().cend();it++) {
        sofa::core::objectmodel::BaseData* data = *it;
        if (data->getName() == name) return AssistPython::makePyPtr(data);
    }

    return AssistPython::returnError(std::string("No data named ") + name  + std::string(" in ") + obj->getName());
})
.add<sofa::core::objectmodel::BaseObject>("list_data", "Get a data of the component",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");

    sofa::core::objectmodel::BaseObject * obj = AssistPython::reinterpret_self<sofa::core::objectmodel::BaseObject>(self);
    std::cout << "Avalaible data for " << obj->getTypeName() << "are :" << std::endl;
    for (auto it=obj->getDataFields().cbegin();it != obj->getDataFields().cend();it++) {
        sofa::core::objectmodel::BaseData* data = *it;
        std::cout << data->getName() << std::endl;
    }

    return AssistPython::returnNone();
});

}
