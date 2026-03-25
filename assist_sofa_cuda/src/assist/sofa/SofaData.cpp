//#include <assist/sofa/data/FromSofaData.h>
#include <assist/core/ObjectFactory.h>
#include <sofa/gpu/cuda/CudaTypes.h>
#include <sofa/simulation/RequiredPlugin.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/core/helper/PluginRepository.h>
#include <SofaCUDA/init.h>
#include <sofa/gpu/cuda/CudaTypes.h>
#include <SofaCUDA/component/statecontainer/CudaMechanicalObject.inl>
#include <sofa/core/ObjectFactory.h>
#include <sofa/component/statecontainer/MappedObject.inl>
#include <sofa/core/State.inl>


// namespace sofa::gui::component::performer{

//     extern void registerMouseInteractor(sofa::core::ObjectFactory* factory);
// }
// namespace sofa::gpu::cuda {


//     extern void registerHexahedronTLEDForceField(sofa::core::ObjectFactory* factory);
//     extern void registerVisualModel(sofa::core::ObjectFactory* factory);
//     extern void registerTetrahedronTLEDForceField(sofa::core::ObjectFactory* factory);
//     extern void registerIndexValueMapper(sofa::core::ObjectFactory* factory);
//     extern void registerBoxROI(sofa::core::ObjectFactory* factory);
//     extern void registerSphereROI(sofa::core::ObjectFactory* factory);
//     extern void registerNearestPointROI(sofa::core::ObjectFactory* factory);
//     extern void registerSphereForceField(sofa::core::ObjectFactory* factory);
//     extern void registerEllipsoidForceField(sofa::core::ObjectFactory* factory);
//     extern void registerPlaneForceField(sofa::core::ObjectFactory* factory);
//     extern void registerConstantForceField(sofa::core::ObjectFactory* factory);
//     extern void registerLinearForceField(sofa::core::ObjectFactory* factory);
//     extern void registerUniformMass(sofa::core::ObjectFactory* factory);
//     extern void registerDiagonalMass(sofa::core::ObjectFactory* factory);
//     extern void registerMeshMatrixMass(sofa::core::ObjectFactory* factory);
//     extern void registerLineCollisionModel(sofa::core::ObjectFactory* factory);
//     extern void registerSphereCollisionModel(sofa::core::ObjectFactory* factory);
//     extern void registerTriangleCollisionModel(sofa::core::ObjectFactory* factory);
//     extern void registerPointCollisionModel(sofa::core::ObjectFactory* factory);
//     extern void registerPenalityContactForceField(sofa::core::ObjectFactory* factory);
//     extern void registerBilateralLagrangianConstraint(sofa::core::ObjectFactory* factory);
//     extern void registerLinearSolverConstraintCorrection(sofa::core::ObjectFactory* factory);
//     extern void registerUncoupledConstraintCorrection(sofa::core::ObjectFactory* factory);
//     extern void registerPrecomputedConstraintCorrection(sofa::core::ObjectFactory* factory);
//     extern void registerLinearVelocityProjectiveConstraint(sofa::core::ObjectFactory* factory);
//     extern void registerFixedProjectiveConstraint(sofa::core::ObjectFactory* factory);
//     extern void registerLinearMovementProjectiveConstraint(sofa::core::ObjectFactory* factory);
//     extern void registerFixedTranslationProjectiveConstraint(sofa::core::ObjectFactory* factory);
//     extern void registerTetrahedralTensorMassForceField(sofa::core::ObjectFactory* factory);
//     extern void registerStandardTetrahedralFEMForceField(sofa::core::ObjectFactory* factory);
//     extern void registerHexahedronFEMForceField(sofa::core::ObjectFactory* factory);
//     extern void registerTriangularFEMForceFieldOptim(sofa::core::ObjectFactory* factory);
//     extern void registerTetrahedronFEMForceField(sofa::core::ObjectFactory* factory);
//     extern void registerRestShapeSpringsForceField(sofa::core::ObjectFactory* factory);
//     extern void registerSpringForceField(sofa::core::ObjectFactory* factory);
//     extern void registerMeshSpringForceField(sofa::core::ObjectFactory* factory);
//     extern void registerTriangleBendingSprings(sofa::core::ObjectFactory* factory);
//     extern void registerQuadBendingSprings(sofa::core::ObjectFactory* factory);
//     extern void registerRigidMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping_3f1_d(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping_3f1_f(sofa::core::ObjectFactory* /*factory*/);
//     extern void registerIdentityMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping_3f1_3f(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping_3f1(sofa::core::ObjectFactory* factory);
//     extern void registerSubsetMultiMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBeamLinearMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping_f(sofa::core::ObjectFactory* /*factory*/);
//     extern void registerSubsetMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping(sofa::core::ObjectFactory* factory);
//     extern void registerBarycentricMapping_3f(sofa::core::ObjectFactory* factory);
//     extern void registerMechanicalObject(sofa::core::ObjectFactory* factory);
//     extern void registerMappedObject(sofa::core::ObjectFactory* factory);

// }


namespace assist::sofaplugin {

int SofaCudaVectorVec3f = core::RegisterTemplateObject(R"(* The `CudaTypes` header defines GPU-accelerated vector and rigid body types for SOFA.
     * It provides `CudaVector<T>` for device vectors, specialized 1D/2D/3D/6D vectors,
     * and rigid body types (`CudaRigidTypes<2/3,T>`) with position, orientation, and
     * derivative support. Utility functions include `set`, `get`, `add`, and `interpolate`,
     * along with host read/write accessors and type traits for seamless integration
     * with SOFA's linear algebra and mass components.)")
.add_data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>>()
.add_data<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>>();

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {


    auto plugin = sofa::core::objectmodel::New<sofa::simulation::RequiredPlugin>();
    plugin->setName("assist_sofa_cuda_SofaCUDA.Core");
    plugin->d_pluginName.beginEdit()->push_back(std::string("SofaCUDA.Core"));
    plugin->d_pluginName.endEdit();
    plugin->loadPlugin();

    plugin = sofa::core::objectmodel::New<sofa::simulation::RequiredPlugin>();
    plugin->setName("assist_sofa_cuda_SofaCUDA");
    plugin->d_pluginName.beginEdit()->push_back(std::string("SofaCUDA"));
    plugin->d_pluginName.endEdit();
    plugin->loadPlugin();

//     sofa::gui::component::performer::registerMouseInteractor(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerHexahedronTLEDForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerVisualModel(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerTetrahedronTLEDForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerIndexValueMapper(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBoxROI(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerSphereROI(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerNearestPointROI(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerSphereForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerEllipsoidForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerPlaneForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerConstantForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerLinearForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerUniformMass(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerDiagonalMass(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerMeshMatrixMass(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerLineCollisionModel(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerSphereCollisionModel(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerTriangleCollisionModel(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerPointCollisionModel(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerPenalityContactForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBilateralLagrangianConstraint(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerLinearSolverConstraintCorrection(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerUncoupledConstraintCorrection(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerPrecomputedConstraintCorrection(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerLinearVelocityProjectiveConstraint(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerFixedProjectiveConstraint(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerLinearMovementProjectiveConstraint(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerFixedTranslationProjectiveConstraint(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerTetrahedralTensorMassForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerStandardTetrahedralFEMForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerHexahedronFEMForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerTriangularFEMForceFieldOptim(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerTetrahedronFEMForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerRestShapeSpringsForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerSpringForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerMeshSpringForceField(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerTriangleBendingSprings(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerQuadBendingSprings(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerRigidMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping_3f1_d(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping_3f1_f(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerIdentityMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping_3f1_3f(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping_3f1(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerSubsetMultiMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBeamLinearMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping_f(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerSubsetMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerBarycentricMapping_3f(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerMechanicalObject(sofa::core::ObjectFactory::getInstance());
//     sofa::gpu::cuda::registerMappedObject(sofa::core::ObjectFactory::getInstance());
}

}

