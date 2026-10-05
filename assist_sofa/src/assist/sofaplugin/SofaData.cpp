#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/DataNode.h>

#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/type/Quat.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>

#include <string>
#include <type_traits>

namespace assist::sofaplugin {

namespace {

using RigidDeriv3d = sofa::defaulttype::RigidDeriv<3, double>;
using RigidCoord3d = sofa::defaulttype::RigidCoord<3, double>;

using Vec2d = sofa::type::Vec<2, double>;
using Vec3d = sofa::type::Vec<3, double>;
using Vec4d = sofa::type::Vec<4, double>;
using Vec6d = sofa::type::Vec<6, double>;

using Vec2f = sofa::type::Vec<2, float>;
using Vec3f = sofa::type::Vec<3, float>;
using Vec4f = sofa::type::Vec<4, float>;
using Vec6f = sofa::type::Vec<6, float>;

using Vec2i = sofa::type::Vec<2, int>;
using Vec3i = sofa::type::Vec<3, int>;
using Vec4i = sofa::type::Vec<4, int>;

using Vec2u = sofa::type::Vec<2, unsigned>;
using Vec3u = sofa::type::Vec<3, unsigned>;
using Vec4u = sofa::type::Vec<4, unsigned>;

int registerNativeSofaDataTypes()
{
    auto registration = core::ObjectFactory::RegisterData();

    // Native SOFA fixed-size values.  Registering them here makes a SOFA
    // BaseData<T> and an Assist DataNode<T> expose the exact same runtime type,
    // so direct Data links do not need an intermediate conversion node.
    registration
        .add<Vec2d>("Assist data for sofa::type::Vec<2,double>.")
        .add<Vec3d>("Assist data for sofa::type::Vec<3,double>.")
        .add<Vec4d>("Assist data for sofa::type::Vec<4,double>.")
        .add<Vec6d>("Assist data for sofa::type::Vec<6,double>.")
        .add<Vec2f>("Assist data for sofa::type::Vec<2,float>.")
        .add<Vec3f>("Assist data for sofa::type::Vec<3,float>.")
        .add<Vec4f>("Assist data for sofa::type::Vec<4,float>.")
        .add<Vec6f>("Assist data for sofa::type::Vec<6,float>.")
        .add<Vec2i>("Assist data for sofa::type::Vec<2,int>.")
        .add<Vec3i>("Assist data for sofa::type::Vec<3,int>.")
        .add<Vec4i>("Assist data for sofa::type::Vec<4,int>.")
        .add<Vec2u>("Assist data for sofa::type::Vec<2,unsigned>.")
        .add<Vec3u>("Assist data for sofa::type::Vec<3,unsigned>.")
        .add<Vec4u>("Assist data for sofa::type::Vec<4,unsigned>.")
        .add<sofa::type::Quatd>("Assist data for a quaternion using SOFA types.")
        .add<RigidCoord3d>("Assist data for a rigid 3D coordinate using SOFA types.")
        .add<RigidDeriv3d>("Assist data for a rigid 3D derivative using SOFA types.");

    // Native SOFA dynamic containers.  These are common SOFA Data value types
    // and must remain SOFA containers so a wrapped BaseData can be linked
    // directly to an Assist DataNode with no ownership or ABI mismatch.
    registration
        .add<sofa::type::vector<float>>("Assist data for sofa::type::vector<float>.")
        .add<sofa::type::vector<double>>("Assist data for sofa::type::vector<double>.")
        .add<sofa::type::vector<int>>("Assist data for sofa::type::vector<int>.")
        .add<sofa::type::vector<unsigned>>("Assist data for sofa::type::vector<unsigned>.")
        .add<sofa::type::vector<std::string>>("Assist data for sofa::type::vector<std::string>.")
        .add<sofa::type::vector<sofa::type::vector<double>>>("Assist data for nested SOFA double vectors.")
        .add<sofa::type::vector<Vec2d>>("Assist data for a SOFA vector of Vec2d values.")
        .add<sofa::type::vector<Vec3d>>("Assist data for a SOFA vector of Vec3d values.")
        .add<sofa::type::vector<Vec4d>>("Assist data for a SOFA vector of Vec4d values.")
        .add<sofa::type::vector<Vec6d>>("Assist data for a SOFA vector of Vec6d values.")
        .add<sofa::type::vector<Vec2i>>("Assist data for a SOFA vector of Vec2i values.")
        .add<sofa::type::vector<Vec3i>>("Assist data for a SOFA vector of Vec3i values.")
        .add<sofa::type::vector<Vec4i>>("Assist data for a SOFA vector of Vec4i values.")
        .add<sofa::type::vector<Vec2u>>("Assist data for a SOFA vector of Vec2u values.")
        .add<sofa::type::vector<Vec3u>>("Assist data for a SOFA vector of Vec3u values.")
        .add<sofa::type::vector<Vec4u>>("Assist data for a SOFA vector of Vec4u values.")
        .add<sofa::type::vector<RigidCoord3d>>("Assist data for a vector of rigid 3D coordinates using SOFA types.")
        .add<sofa::type::vector<RigidDeriv3d>>("Assist data for a vector of rigid 3D derivatives using SOFA types.");

    // Depending on the SOFA version, sofa::Index may or may not be the same C++
    // type as unsigned.  Avoid registering the exact same DataNode type twice.
    if constexpr (!std::is_same_v<sofa::Index, unsigned>) {
        registration.add<sofa::type::vector<sofa::Index>>(
            "Assist data for sofa::type::vector<sofa::Index>.");
    }

    return 0;
}

} // namespace

int SofaNativeDataTypes = registerNativeSofaDataTypes();

} // namespace assist::sofaplugin
