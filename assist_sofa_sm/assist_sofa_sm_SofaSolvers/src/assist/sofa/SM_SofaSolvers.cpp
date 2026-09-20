#include <sofasolvers/SparseLDLSolverImpl.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <sofa/core/behavior/LinearSolver.h>
#include <sofasolvers/BTDLinearSolver.h>

namespace assist::shared_memory::SofaSolvers {

    static void initPlugin(void) __attribute__((constructor));

    template<class SOLVER>
    void getMatrixFromSolver(SOLVER * solver, SmCallMethodFactory::sm_Args * /*args*/,SmCallMethodFactory::sm_Return * ret [[maybe_unused]]) {
        std::cout << "GET MATRIX : " << solver->getName() << std::endl;
        // std::cout << solver->getMatrix()->colSize() << std::endl;
        // std::vector<typename SOLVER::Real> cols;
        // ret->add(cols);
    }

    template<class SOLVER>
    void addSolver() {
        SmCallMethodFactory::RegisterObjectMethod()
        .add<SOLVER>("getMatrix","Return the matrix",&getMatrixFromSolver<SOLVER>);
    }

    static void initPlugin(void) {
        addSolver<sofa::sofasolvers::BTDLinearSolver<sofa::linearalgebra::BTDMatrix<6, SReal>, sofa::linearalgebra::BlockVector<6, SReal> > >();
    }

}

