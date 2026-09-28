#include <assist/pybinding/SofaModule.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::pylib {

static sofaplugin::SofaRoot * find_sofa_root(const char * path) {
    auto * node=core::RootContext::getRootContext()->getNode(path);
    return dynamic_cast<sofaplugin::SofaRoot *>(node);
}

PyObject * SofaModule::get_sofa_root(PyObject *,PyObject * args) {
    const char * path=nullptr;
    if (!PyArg_ParseTuple(args,"s",&path)) return nullptr;
    auto * root=find_sofa_root(path);
    if (!root) return AssistPython::returnError(std::string("No SofaRoot at path ")+path);
    return AssistPython::makePyPtr(root->getSofaObject());
}

PyObject * SofaModule::get_data_value(PyObject *,PyObject * args) {
    const char * root_path=nullptr;
    const char * node_name=nullptr;
    const char * object_name=nullptr;
    const char * data_name=nullptr;
    if (!PyArg_ParseTuple(args,"ssss",&root_path,&node_name,&object_name,&data_name)) return nullptr;
    auto * root=find_sofa_root(root_path);
    if (!root) return AssistPython::returnError(std::string("No SofaRoot at path ")+root_path);
    auto node=root->getSofaObject()->getChild(node_name);
    if (!node) return AssistPython::returnError(std::string("No SOFA node named ")+node_name);
    auto * object=node->getObject(object_name);
    if (!object) return AssistPython::returnError(std::string("No SOFA object named ")+object_name);
    auto * data=object->findData(data_name);
    if (!data) return AssistPython::returnError(std::string("No SOFA data named ")+data_name);
    return PyUnicode_FromString(data->getValueString().c_str());
}

PyObject * SofaModule::init(PyObject *,PyObject * args) {
    const char * path=nullptr;
    if(!PyArg_ParseTuple(args,"s",&path)) return nullptr;
    auto * root=find_sofa_root(path);
    if(!root) return AssistPython::returnError(std::string("No SofaRoot at path ")+path);
    root->init();
    return AssistPython::returnNone();
}

PyObject * SofaModule::step(PyObject *,PyObject * args) {
    const char * path=nullptr;
    unsigned count=1;
    if (!PyArg_ParseTuple(args,"s|I",&path,&count)) return nullptr;
    auto * root=find_sofa_root(path);
    if (!root) return AssistPython::returnError(std::string("No SofaRoot at path ")+path);
    for (unsigned i=0;i<count;++i) root->step();
    return AssistPython::returnNone();
}

//PyObject * SofaModule::new_vec_d(PyObject */*self*/, PyObject * /*args*/) {
//    return AssistPython::makePyNew<std::vector<double>>();
//}


}
