#include <sofasolvers/SparseLDLSolverImpl.h>
#include <assist/shared_memory/SharedMemoryFactory.h>
#include <sofa/core/behavior/LinearSolver.h>

namespace assist::shared_memory {

    static void initSofaSolversPlugin(void) __attribute__((constructor));

    static void initSofaSolversPlugin(void) {
        SmCallMethodFactory::RegisterObjectMethod()
        .add<sofa::core::behavior::LinearSolver>("getMatrix",[](sofa::core::behavior::LinearSolver* solver, SmCallMethodFactory::sm_Args * /*args*/,SmCallMethodFactory::sm_Return * ret){
            std::cout << "GET MATRIX : " << solver->getName() << std::endl;
            std::cout << solver->getLinearSystem()->getMatrixSize() << std::endl;
        });
    }

}

