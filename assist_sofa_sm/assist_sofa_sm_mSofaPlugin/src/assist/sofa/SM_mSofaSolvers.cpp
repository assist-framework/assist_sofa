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
        if (solver->l_matrix == NULL || solver->l_matrix->colSize() == 0) {
            ret->return_error("Error No matrix allocated");
            return;
        }

        sofa::core::MechanicalParams mparams;
        mparams.setMFactor(1.0);
        mparams.setMFactor(0.0);
        mparams.setMFactor(1.0);

        auto matrix = solver->l_matrix->getCompressedMatrix(&mparams);

        if (matrix == NULL) {
            ret->return_error("Error No matrix allocated");
            return;
        }

        auto cols = matrix->getColptr();
        auto rows = matrix->getRowind();
        auto vals = matrix->getValues();

        unsigned nnz = cols[matrix->colSize()];

        ret->add_raw<int>({matrix->colSize()+1},cols);
        ret->add_raw<int>({nnz},rows);
        ret->add_raw<typename SOLVER::Real>({nnz},vals);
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

