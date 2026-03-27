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

namespace assist::sofaplugin {

int SofaCudaVectorVec3f = core::ObjectFactory::RegisterData()
.add<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>>(        R"(* The `CudaTypes` header defines GPU-accelerated vector and rigid body types for SOFA.
     * It provides `CudaVector<T>` for device vectors, specialized 1D/2D/3D/6D vectors,
     * and rigid body types (`CudaRigidTypes<2/3,T>`) with position, orientation, and
     * derivative support. Utility functions include `set`, `get`, `add`, and `interpolate`,
     * along with host read/write accessors and type traits for seamless integration
     * with SOFA's linear algebra and mass components.)")
.add<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>>(        R"(* The `CudaTypes` header defines GPU-accelerated vector and rigid body types for SOFA.
     * It provides `CudaVector<T>` for device vectors, specialized 1D/2D/3D/6D vectors,
     * and rigid body types (`CudaRigidTypes<2/3,T>`) with position, orientation, and
     * derivative support. Utility functions include `set`, `get`, `add`, and `interpolate`,
     * along with host read/write accessors and type traits for seamless integration
     * with SOFA's linear algebra and mass components.)");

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

}

}

