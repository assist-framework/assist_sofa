//#include <assist/core/model/Context.h>
//#include <assist/pylib/AssistPython.h>
//#include <assist/sofa/data/SofaSimulation.h>
//
////////////////////////////////////////////////////////
///////Evil hack to access private members            //
///////Redefine all the private members as public !!! //
////////////////////////////////////////////////////////
//#define private public
//#define protected public
//
//#include <sofa/component/constraint/lagrangian/solver/GenericConstraintSolver.h>
//
//#undef protected
//#undef private
//
//
//namespace assist::pylib::binding {
//
//int bind_constraintResolution = AssistPython::RegisterPyBinding()
//.add<sofa::component::constraint::lagrangian::solver::GenericConstraintSolver>("getW", "Reinit an object",
//[] (PyObject * self,PyObject * args,PyObject * /*kwds*/) -> PyObject * {
//    if (AssistPython::size(args)) return AssistPython::returnError("the function does not take any argument");
//    _import_array();
//    const int ND{ 1 };
//    npy_intp npysize = 0;
//
//    sofa::component::constraint::lagrangian::solver::GenericConstraintSolver * csolver = AssistPython::reinterpret_self<sofa::component::constraint::lagrangian::solver::GenericConstraintSolver>(self);
//    auto cp = csolver->getConstraintProblem();
//
//    std::cout<<"TOTO 1 "<<std::endl;
//    if (cp == nullptr) return PyArray_SimpleNew(ND,&npysize,AssistPythonType::getNpyType<double>());
//    std::cout<<"TOTO 2 "<<std::endl;
//
//    npysize = cp->getDimension()*cp->getDimension();
//
//    PyObject * obj = PyArray_SimpleNew(ND,&npysize,AssistPythonType::getNpyType<double>());
//    void * data = PyArray_DATA((PyArrayObject*) obj);
//
//    memcpy(data,cp->getW(),cp->getDimension()*cp->getDimension()*sizeof(double));
//
//    return obj;
//
//
////    data.resize(cp->getDimension()*cp->getDimension());
////    for (int i = 0; i< cp->getDimension(); ++i)
////        for (int j = 0; j< cp->getDimension(); ++j)
////            data[i * cp->getDimension() + j] = cp->getW()[i][i];
//////                return SofaPython::toNumPyMat<double>(cp->getDimension(),cp->getDimension(),cp->getW());
//////                return SofaPython::createNewPyObject<sofaterminal::binding::PtrMatrix<double>>(cp->getW(), cp->getDimension(),cp->getDimension());
////    return AssistPython::makePy<sofa::type::vector<double> >(data);
//
//
//});
//
//}
