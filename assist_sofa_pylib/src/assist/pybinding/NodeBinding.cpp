#include <assist/pylib/AssistPython.h>

#include <sofa/core/ObjectFactory.h>
#include <sofa/simulation/TopologyChangeVisitor.h>
#include <sofa/core/topology/TopologyChange.h>
#include <sofa/core/BaseState.h>
#include <sofa/core/ExecParams.h>
#include <sofa/simulation/Node.h>

namespace assist::pylib::binding {

int bind_node = AssistPython::RegisterPyBinding()
.add<sofa::simulation::Node>("getObject",
                             "Retrieve an object from the node.\n"
                             "Parameters:\n"
                             "  objectPath (str): Path or name of the object to retrieve.\n"
                             "Returns:\n"
                             "  BaseObject: The requested object.\n"
                             "Raises:\n"
                             "  Error if the object does not exist.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

    auto pargs = AssistPython::parseArguments<std::string>(args);
    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());
    const std::string & objectPath = *pargs->get<0>();

    sofa::core::objectmodel::BaseObject::SPtr obj = NULL;
    node->get(obj,objectPath);
    if (obj == NULL) return AssistPython::returnError(std::string("ERROR the object ") + objectPath + std::string(" does not exists"));

    return AssistPython::makePyPtr(obj.get());
})

.add<sofa::simulation::Node>("getContext",
                             "Retrieve a child node from the current node.\n"
                             "Parameters:\n"
                             "  path (str): Path to the target node.\n"
                             "Returns:\n"
                             "  Node: The requested node.\n"
                             "Raises:\n"
                             "  Error if the node does not exist.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    auto pargs = AssistPython::parseArguments<std::string>(args);
    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());
    const std::string & path = *pargs->get<0>();

    sofa::simulation::Node * obj = AssistPython::reinterpret_self<sofa::simulation::Node>(self)->getTreeNode(path);
    if (obj == NULL) return AssistPython::returnError(std::string("ERROR the object ") + path + std::string(" does not exists"));

    return AssistPython::makePyPtr(obj);
})

.add<sofa::simulation::Node>("getState",
                             "Get the mechanical state associated with the node.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  BaseState: The node state.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if(AssistPython::size(args))
        return AssistPython::returnError("The function does not takes any argument");

    sofa::simulation::Node * obj = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
    sofa::core::BaseState::SPtr state = obj->getState();

    return AssistPython::makePyPtr(state.get());
})

.add<sofa::simulation::Node>("getTime",
                             "Get the current simulation time.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  float: Current simulation time.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

    double time = node->getTime();

    return AssistPython::makePy(time);
})

.add<sofa::simulation::Node>("getDt",
                             "Get the time step (dt) of the node.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  float: Time step value.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

    double dt = node->getDt();

    return AssistPython::makePy(dt);
})

.add<sofa::simulation::Node>("setDt",
                             "Set the time step (dt) of the node.\n"
                             "Parameters:\n"
                             "  dt (float): New time step value.\n"
                             "Returns:\n"
                             "  None",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    auto pargs = AssistPython::parseArguments<float>(args);
    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());
    float dt = *pargs->get<0>();

    AssistPython::reinterpret_self<sofa::simulation::Node>(self)->setDt(dt);

    return AssistPython::returnNone();
})

.add<sofa::simulation::Node>("listObjects",
                             "Print all objects attached to the node.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  None\n"
                             "Notes:\n"
                             "  Outputs object names and types to stdout.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
    auto vec = node->getNodeObjects();
    for (unsigned i=0;i<vec.size();i++) {
        std::cout << "- " << vec[i]->getName() << " [" << vec[i]->getTypeName() << "<" << vec[i]->getTemplateName() << " >]" << std::endl;
    }
    return AssistPython::returnNone();
})

.add<sofa::simulation::Node>("createObject",
                             "Create a new object in the node.\n"
                             "Parameters:\n"
                             "  type (str): The class name of the object to create.\n"
                             "  **kwargs: Additional attributes passed to the object.\n"
                             "Returns:\n"
                             "  BaseObject: The created object.\n"
                             "Notes:\n"
                             "  Keyword arguments are converted to string attributes.",
[] (PyObject * self,PyObject * args,PyObject * kwds) -> PyObject * {

    auto pargs = AssistPython::parseArguments<std::string>(args);
    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

    const std::string & cn = *pargs->get<0>();
    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",cn);

    if (kwds != NULL && Py_SIZE(kwds)>0) {
        PyObject *PyKey, *PyValue;
        Py_ssize_t PyPos = 0;
        while (PyDict_Next(kwds, &PyPos, &PyKey, &PyValue)) {
            PyObject * key_bytes = PyUnicode_AsEncodedString(PyKey, "UTF-8", "strict");
            PyObject * value_bytes = PyUnicode_AsEncodedString(PyValue, "UTF-8", "strict");

            char * key = PyBytes_AS_STRING(key_bytes);
            char * value = PyBytes_AS_STRING(value_bytes);

            arg.setAttribute(key,value);
        }
    }

    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
    sofa::core::objectmodel::BaseObject::SPtr obj = sofa::core::ObjectFactory::getInstance()->createObject(node, &arg);
    if (obj == NULL) return NULL;

    return AssistPython::makePyPtr(obj.get());
})

.add<sofa::simulation::Node>("propagateTopologicalChanges",
                             "Propagate topological changes through the scene graph.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  None",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args)) return AssistPython::returnError("The function does not takes any argument");

    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
    sofa::simulation::TopologyChangeVisitor(sofa::core::ExecParams::defaultInstance(), node->getTopology()).execute(node);

    return AssistPython::returnNone();
})

.add<sofa::simulation::Node>("getGravity",
                             "Get the gravity vector of the node.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  Vec3: Gravity vector.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args))
        return AssistPython::returnError("the function does not take any argument");

    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

    Vec3d g = Vec3d(node->getGravity().data());
    return AssistPython::makePy(g);
})

.add<sofa::simulation::Node>("getAnimateStatus",
                             "Check whether the node is animated.\n"
                             "Parameters:\n"
                             "  None\n"
                             "Returns:\n"
                             "  bool: True if the node is animated, False otherwise.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
    if (AssistPython::size(args))
        return AssistPython::returnError("the function does not take any argument");

    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
    bool isAnimated = node->getAnimate();
    return AssistPython::makePy(isAnimated);
})



.add<sofa::simulation::Node>("setGravity",
                             "Set the gravity vector of the node.\n"
                             "Parameters:\n"
                             "  gravity (Vec3) OR\n"
                             "  gx (float), gy (float), gz (float): Gravity components.\n"
                             "Returns:\n"
                             "  None\n"
                             "Raises:\n"
                             "  Error if parameters are invalid.",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {

    {
        auto pargs = AssistPython::parseArguments<sofa::type::Vec3>(args);
        if (pargs->isValid()) {
            sofa::type::Vec3d gravity = *pargs->get<0>();
            AssistPython::reinterpret_self<sofa::simulation::Node>(self)->setGravity(gravity);
            return AssistPython::returnNone();
        }
    }

    {
        auto pargs = AssistPython::parseArguments<double,double,double>(args);
        if (pargs->isValid()) {
            sofa::type::Vec3d gravity(*pargs->get<0>(),
                                      *pargs->get<1>(),
                                      *pargs->get<2>());

            AssistPython::reinterpret_self<sofa::simulation::Node>(self)->setGravity(gravity);
            return AssistPython::returnNone();
        }
    }

    return AssistPython::returnError("No compatible parameters");
})
.add<sofa::simulation::Node>("setActive",
                             "Enable or disable the node.\n"
                             "Parameters:\n"
                             "  active (bool): True to activate, False to deactivate.\n"
                             "Returns:\n"
                             "  None",
[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {

    auto pargs = AssistPython::parseArguments<bool>(args);

    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

    bool active = *pargs->get<0>();

    auto * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
    node->setActive(active);


    return AssistPython::returnNone();
})

;

}
