#include <sofasolvers/SparseLDLSolverImpl.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <sofa/core/behavior/LinearSolver.h>
#include <sofa/msofaplugin/solver/MSparseLDLSolver.h>
#include <sofa/gpu/cuda/solver/MCudaSparseLDLSolver.h>
#include <sofa/gpu/cuda/matrix/CudaFullIncomingSparseMatrix.h>
#include <sofa/msofaplugin/solver/AsyncSparseLDLUtils.h>

namespace assist::shared_memory {

    static void initSofaSolversPlugin(void) __attribute__((constructor));

    template<class SOLVER>
    void getMatrixFromSolver(SOLVER * solver, SmCallMethodFactory::sm_Args * /*args*/,SmCallMethodFactory::sm_Return * ret) {
        std::cout << "GET MATRIX : " << solver->getName() << std::endl;
        std::cout << solver->getMatrix()->colSize() << std::endl;
        std::vector<typename SOLVER::Real> cols;
        ret->add(cols);
    }

    template<class SOLVER>
    void addSolver() {
        SmCallMethodFactory::RegisterObjectMethod()
        .add<SOLVER>("getMatrix","Return the matric in shared memory",&getMatrixFromSolver<SOLVER>);
    }

    static void initSofaSolversPlugin(void) {
        addSolver<sofa::msofaplugin::solver::MCudaSparseLDLSolver<sofa::msofaplugin::matrix::CudaFullIncomingSparseMatrix<float> > >();
        addSolver<sofa::msofaplugin::solver::MCudaSparseLDLSolver<sofa::msofaplugin::matrix::CudaFullIncomingSparseMatrix<double> > >();
        addSolver<sofa::msofaplugin::solver::MCudaSparseLDLSolver<sofa::msofaplugin::matrix::CudaFullIncomingSparseMatrix<float>, sofa::msofaplugin::solver::AsyncThreadManager > >();
        addSolver<sofa::msofaplugin::solver::MCudaSparseLDLSolver<sofa::msofaplugin::matrix::CudaFullIncomingSparseMatrix<double>, sofa::msofaplugin::solver::AsyncThreadManager > >();
    }

}

