#include <assist/pylib/AssistPython.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/model/DataNode.h>

namespace assist::python::binding {

int bind_simu_rootNode = AssistPython::RegisterCommand()
.add<core::DataNode<assist::sofaplugin::DataSofaSimulation> >("get_sofa_root", "Get the sofa root object",
[] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    assist::core::BaseDataNode * data_base = AssistPython::reinterpret_self<core::BaseDataNode>(self);

	//Passing directly to a reinterpret_cast doesn't work properly, the resulting point is misplaced.
		assist::core::DataNode<assist::sofaplugin::DataSofaSimulation > * flowData = dynamic_cast<assist::core::DataNode<assist::sofaplugin::DataSofaSimulation > *>(data_base);

    if (flowData == NULL) return AssistPython::returnError("Error the pointer is null");


    sofa::simulation::Node::SPtr node = flowData->getValue().getRoot();
    if (node==NULL) {
        return AssistPython::returnError("Error the sofa node is null");
    }

    return AssistPython::makePyPtr(node.get());
})
;

int bind_sofa_rootNode = AssistPython::RegisterCommand()
.add<core::DataNode<assist::sofaplugin::DataSofaSimulation> >("step", "Get the sofa root object",
[] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    assist::core::BaseDataNode * data_base = AssistPython::reinterpret_self<core::BaseDataNode>(self);

	//Passing directly to a reinterpret_cast doesn't work properly, the resulting point is misplaced.
	assist::core::DataNode<assist::sofaplugin::DataSofaSimulation > * flowData = dynamic_cast<assist::core::DataNode<assist::sofaplugin::DataSofaSimulation > *>(data_base);

    if (flowData == NULL) return AssistPython::returnError("Error the pointer is null");

	flowData->getValue().stepSimulation();

    return AssistPython::returnNone();
})

;

}
