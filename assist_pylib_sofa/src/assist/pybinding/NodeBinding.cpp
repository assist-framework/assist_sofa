//#include <assist/pylib/AssistPython.h>

//#include <sofa/core/ObjectFactory.h>
//#include <sofa/simulation/TopologyChangeVisitor.h>
//#include <sofa/core/topology/TopologyChange.h>
//#include <sofa/core/BaseState.h>
//#include <sofa/core/ExecParams.h>

//namespace assist::pylib::binding {

//int bind_node = AssistPython::RegisterCommand()
//.add<sofa::simulation::Node>("getObject", "Get an object from the graph",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

//    auto pargs = AssistPython::parseArguments<std::string>(args);
//    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());
//    const std::string & objectPath = *pargs->get<0>();

//    sofa::core::objectmodel::BaseObject::SPtr obj = NULL;
//    node->get(obj,objectPath);
//    if (obj == NULL) return AssistPython::returnError(std::string("ERROR the object ") + objectPath + std::string(" does not exists"));

//    return AssistPython::makePyPtr(obj.get());
//})

//.add<sofa::simulation::Node>("getContext", "Get a node from the graph",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    auto pargs = AssistPython::parseArguments<std::string>(args);
//    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());
//    const std::string & path = *pargs->get<0>();

//    sofa::simulation::Node * obj = AssistPython::reinterpret_self<sofa::simulation::Node>(self)->getTreeNode(path);
//    if (obj == NULL) return AssistPython::returnError(std::string("ERROR the object ") + path + std::string(" does not exists"));

//    return AssistPython::makePyPtr(obj);
//})

//.add<sofa::simulation::Node>("getState", "Get a node from the graph",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if(AssistPython::size(args))
//        return AssistPython::returnError("The function does not takes any argument");

//    sofa::simulation::Node * obj = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
//    sofa::core::BaseState::SPtr state = obj->getState();

//    return AssistPython::makePyPtr(state.get());
//})

//.add<sofa::simulation::Node>("getTime", "Get the time of the simulation",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

//    double time = node->getTime();

//    return AssistPython::makePy(time);
//})

//.add<sofa::simulation::Node>("getDt", "Get the dt parameter of the node",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);

//    double dt = node->getDt();

//    return AssistPython::makePy(dt);
//})

//.add<sofa::simulation::Node>("setDt", "Set the dt parameter of the node",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    auto pargs = AssistPython::parseArguments<float>(args);
//    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());
//    float dt = *pargs->get<0>();

//    AssistPython::reinterpret_self<sofa::simulation::Node>(self)->setDt(dt);

//    return AssistPython::returnNone();
//})

//.add<sofa::simulation::Node>("listObjects", "Set the dt parameter of the node",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
//    auto vec = node->getNodeObjects();
//    for (unsigned i=0;i<vec.size();i++) {
//        std::cout << "- " << vec[i]->getName() << " [" << vec[i]->getTypeName() << "<" << vec[i]->getTemplateName() << " >]" << std::endl;
//    }
//    return AssistPython::returnNone();
//})

//.add<sofa::simulation::Node>("createObject", "Create an object",
//[] (PyObject * self,PyObject * args,PyObject * kwds) -> PyObject * {

//    auto pargs = AssistPython::parseArguments<std::string>(args);
//    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

//    const std::string & cn = *pargs->get<0>();
//    sofa::core::objectmodel::BaseObjectDescription arg;
//    arg.setAttribute("type",cn);

//    if (kwds != NULL && Py_SIZE(kwds)>0) {
//        PyObject *PyKey, *PyValue;
//        Py_ssize_t PyPos = 0;
//        while (PyDict_Next(kwds, &PyPos, &PyKey, &PyValue)) {
//            PyObject * key_bytes = PyUnicode_AsEncodedString(PyKey, "UTF-8", "strict");
//            PyObject * value_bytes = PyUnicode_AsEncodedString(PyValue, "UTF-8", "strict");

//            char * key = PyBytes_AS_STRING(key_bytes);
//            char * value = PyBytes_AS_STRING(value_bytes);

//            arg.setAttribute(key,value);
//        }
//    }

//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
//    sofa::core::objectmodel::BaseObject::SPtr obj = sofa::core::ObjectFactory::getInstance()->createObject(node, &arg);
//    if (obj == NULL) return NULL;

//    return AssistPython::makePyPtr(obj.get());
//})

//.add<sofa::simulation::Node>("propagateTopologicalChanges", "Send topological change visitor",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args)) return AssistPython::returnError("The function does not takes any argument");

//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
//    sofa::simulation::TopologyChangeVisitor(sofa::core::ExecParams::defaultInstance(), node->getTopology()).execute(node);

//    return AssistPython::returnNone();
//})

//.add<sofa::simulation::Node>("getGravity", "Get the gravity of the node",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args))
//        return AssistPython::returnError("the function does not take any argument");

//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
////    const sofa::type::Vec3 & gravirty = node->getGravity();
//    return AssistPython::makePyPtr(&node->getGravity());
//})

//.add<sofa::simulation::Node>("getAnimateStatus", "Get the animate status of the scene",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args))
//        return AssistPython::returnError("the function does not take any argument");

//    sofa::simulation::Node * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
//    unsigned isAnimated = node->getAnimate();
//    return AssistPython::makePy(isAnimated);
//})



//.add<sofa::simulation::Node>("setGravity", "Get the gravity of the node",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {

//    {
//        auto pargs = AssistPython::parseArguments<sofa::type::Vec3>(args);
//        if (pargs->isValid()) {
//            sofa::type::Vec3d gravity = *pargs->get<0>();
//            AssistPython::reinterpret_self<sofa::simulation::Node>(self)->setGravity(gravity);
//            return AssistPython::returnNone();
//        }
//    }

//    {
//        auto pargs = AssistPython::parseArguments<double,double,double>(args);
//        if (pargs->isValid()) {
//            sofa::type::Vec3d gravity(*pargs->get<0>(),
//                                      *pargs->get<1>(),
//                                      *pargs->get<2>());

//            AssistPython::reinterpret_self<sofa::simulation::Node>(self)->setGravity(gravity);
//            return AssistPython::returnNone();
//        }
//    }

//    return AssistPython::returnError("No compatible parameters");
//})
//.add<sofa::simulation::Node>("activate", "Get the gravity of the node",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {

//    auto pargs = AssistPython::parseArguments<bool>(args);

//    if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

//    bool active = *pargs->get<0>();

//    auto * node = AssistPython::reinterpret_self<sofa::simulation::Node>(self);
//    node->setActive(active);


//    return AssistPython::returnNone();
//})

//;

//}
