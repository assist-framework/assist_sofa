#include <assist/pylib/AssistPython.h>

#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <SofaPython3/PythonFactory.h>

namespace assist::pylib {

static PyObject * create_sofa_object(sofa::core::objectmodel::Base *, PyWrapper::SPtr ) {
    //    sofapython3::PythonFactory::
    //    static pybind11::object toPython(sofa::core::objectmodel::Base* object);
    //    static pybind11::object toPython(const sofa::core::objectmodel::BaseData* data);


    //    pybind11::object obj;

    //    obj.handle.ptr();
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    PyWrapperCreatorFactory::add<sofa::core::objectmodel::Base>(&create_sofa_object);
}

}
