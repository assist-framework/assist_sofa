#include <assist/sofaplugin/AssistSofaTypes.h>

#include <assist/core/type/Vec.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>

#include <string>
#include <vector>

namespace assist::sofaplugin {

namespace {

template<int N, class ASSIST_SCALAR, class SOFA_SCALAR>
void copyToSofaVec(
    const assist::Vec<N, ASSIST_SCALAR> & source,
    sofa::type::Vec<N, SOFA_SCALAR> & target)
{
    for (int i = 0; i < N; ++i) {
        target[i] = static_cast<SOFA_SCALAR>(source[i]);
    }
}

template<int N, class ASSIST_SCALAR, class SOFA_SCALAR>
void copyFromSofaVec(
    assist::Vec<N, ASSIST_SCALAR> & target,
    const sofa::type::Vec<N, SOFA_SCALAR> & source)
{
    for (int i = 0; i < N; ++i) {
        target[i] = static_cast<ASSIST_SCALAR>(source[i]);
    }
}

template<class ASSIST_T, class SOFA_T>
void copyToSofaVector(
    const std::vector<ASSIST_T> & source,
    sofa::type::vector<SOFA_T> & target)
{
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        target[i] = static_cast<SOFA_T>(source[i]);
    }
}

template<class ASSIST_T, class SOFA_T>
void copyFromSofaVector(
    std::vector<ASSIST_T> & target,
    const sofa::type::vector<SOFA_T> & source)
{
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        target[i] = static_cast<ASSIST_T>(source[i]);
    }
}

template<int N, class ASSIST_SCALAR, class SOFA_SCALAR>
void copyToSofaVecVector(
    const std::vector<assist::Vec<N, ASSIST_SCALAR>> & source,
    sofa::type::vector<sofa::type::Vec<N, SOFA_SCALAR>> & target)
{
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        copyToSofaVec<N>(source[i], target[i]);
    }
}

template<int N, class ASSIST_SCALAR, class SOFA_SCALAR>
void copyFromSofaVecVector(
    std::vector<assist::Vec<N, ASSIST_SCALAR>> & target,
    const sofa::type::vector<sofa::type::Vec<N, SOFA_SCALAR>> & source)
{
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        copyFromSofaVec<N>(target[i], source[i]);
    }
}

} // namespace

// Fixed-size native SOFA values that were missing from AssistSofaTypes.cpp.
template<>
void toSofa(const Vec2d & source, sofa::type::Vec<2, double> & target)
{
    copyToSofaVec<2>(source, target);
}

template<>
void fromSofa(Vec2d & target, const sofa::type::Vec<2, double> & source)
{
    copyFromSofaVec<2>(target, source);
}

template<>
void toSofa(const Vec4d & source, sofa::type::Vec<4, double> & target)
{
    copyToSofaVec<4>(source, target);
}

template<>
void fromSofa(Vec4d & target, const sofa::type::Vec<4, double> & source)
{
    copyFromSofaVec<4>(target, source);
}

template<>
void toSofa(const Vec2f & source, sofa::type::Vec<2, float> & target)
{
    copyToSofaVec<2>(source, target);
}

template<>
void fromSofa(Vec2f & target, const sofa::type::Vec<2, float> & source)
{
    copyFromSofaVec<2>(target, source);
}

template<>
void toSofa(const Vec3f & source, sofa::type::Vec<3, float> & target)
{
    copyToSofaVec<3>(source, target);
}

template<>
void fromSofa(Vec3f & target, const sofa::type::Vec<3, float> & source)
{
    copyFromSofaVec<3>(target, source);
}

template<>
void toSofa(const Vec4f & source, sofa::type::Vec<4, float> & target)
{
    copyToSofaVec<4>(source, target);
}

template<>
void fromSofa(Vec4f & target, const sofa::type::Vec<4, float> & source)
{
    copyFromSofaVec<4>(target, source);
}

template<>
void toSofa(const Vec6f & source, sofa::type::Vec<6, float> & target)
{
    copyToSofaVec<6>(source, target);
}

template<>
void fromSofa(Vec6f & target, const sofa::type::Vec<6, float> & source)
{
    copyFromSofaVec<6>(target, source);
}

// Native SOFA dynamic containers used by ordinary SOFA Data fields.
template<>
void toSofa(const std::vector<int> & source, sofa::type::vector<int> & target)
{
    copyToSofaVector(source, target);
}

template<>
void fromSofa(std::vector<int> & target, const sofa::type::vector<int> & source)
{
    copyFromSofaVector(target, source);
}

template<>
void toSofa(const std::vector<float> & source, sofa::type::vector<float> & target)
{
    copyToSofaVector(source, target);
}

template<>
void fromSofa(std::vector<float> & target, const sofa::type::vector<float> & source)
{
    copyFromSofaVector(target, source);
}

template<>
void toSofa(
    const std::vector<std::string> & source,
    sofa::type::vector<std::string> & target)
{
    target.assign(source.begin(), source.end());
}

template<>
void fromSofa(
    std::vector<std::string> & target,
    const sofa::type::vector<std::string> & source)
{
    target.assign(source.begin(), source.end());
}

// Arrays of native fixed-size values.  Vec3d already existed; the missing
// families are registered here so vector-valued SOFA Data can be connected
// directly through the same conversion mechanism.
template<>
void toSofa(
    const std::vector<Vec2d> & source,
    sofa::type::vector<sofa::type::Vec<2, double>> & target)
{
    copyToSofaVecVector<2>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec2d> & target,
    const sofa::type::vector<sofa::type::Vec<2, double>> & source)
{
    copyFromSofaVecVector<2>(target, source);
}

template<>
void toSofa(
    const std::vector<Vec4d> & source,
    sofa::type::vector<sofa::type::Vec<4, double>> & target)
{
    copyToSofaVecVector<4>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec4d> & target,
    const sofa::type::vector<sofa::type::Vec<4, double>> & source)
{
    copyFromSofaVecVector<4>(target, source);
}

template<>
void toSofa(
    const std::vector<Vec6d> & source,
    sofa::type::vector<sofa::type::Vec<6, double>> & target)
{
    copyToSofaVecVector<6>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec6d> & target,
    const sofa::type::vector<sofa::type::Vec<6, double>> & source)
{
    copyFromSofaVecVector<6>(target, source);
}

template<>
void toSofa(
    const std::vector<Vec2f> & source,
    sofa::type::vector<sofa::type::Vec<2, float>> & target)
{
    copyToSofaVecVector<2>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec2f> & target,
    const sofa::type::vector<sofa::type::Vec<2, float>> & source)
{
    copyFromSofaVecVector<2>(target, source);
}

template<>
void toSofa(
    const std::vector<Vec3f> & source,
    sofa::type::vector<sofa::type::Vec<3, float>> & target)
{
    copyToSofaVecVector<3>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec3f> & target,
    const sofa::type::vector<sofa::type::Vec<3, float>> & source)
{
    copyFromSofaVecVector<3>(target, source);
}

template<>
void toSofa(
    const std::vector<Vec4f> & source,
    sofa::type::vector<sofa::type::Vec<4, float>> & target)
{
    copyToSofaVecVector<4>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec4f> & target,
    const sofa::type::vector<sofa::type::Vec<4, float>> & source)
{
    copyFromSofaVecVector<4>(target, source);
}

template<>
void toSofa(
    const std::vector<Vec6f> & source,
    sofa::type::vector<sofa::type::Vec<6, float>> & target)
{
    copyToSofaVecVector<6>(source, target);
}

template<>
void fromSofa(
    std::vector<Vec6f> & target,
    const sofa::type::vector<sofa::type::Vec<6, float>> & source)
{
    copyFromSofaVecVector<6>(target, source);
}

int regNativeSofaConversions = RegisterSofaTypeConversion()
    .add<Vec2d, sofa::type::Vec<2, double>>()
    .add<Vec4d, sofa::type::Vec<4, double>>()
    .add<Vec2f, sofa::type::Vec<2, float>>()
    .add<Vec3f, sofa::type::Vec<3, float>>()
    .add<Vec4f, sofa::type::Vec<4, float>>()
    .add<Vec6f, sofa::type::Vec<6, float>>()
    .add<std::vector<int>, sofa::type::vector<int>>()
    .add<std::vector<float>, sofa::type::vector<float>>()
    .add<std::vector<std::string>, sofa::type::vector<std::string>>()
    .add<std::vector<Vec2d>, sofa::type::vector<sofa::type::Vec<2, double>>>()
    .add<std::vector<Vec4d>, sofa::type::vector<sofa::type::Vec<4, double>>>()
    .add<std::vector<Vec6d>, sofa::type::vector<sofa::type::Vec<6, double>>>()
    .add<std::vector<Vec2f>, sofa::type::vector<sofa::type::Vec<2, float>>>()
    .add<std::vector<Vec3f>, sofa::type::vector<sofa::type::Vec<3, float>>>()
    .add<std::vector<Vec4f>, sofa::type::vector<sofa::type::Vec<4, float>>>()
    .add<std::vector<Vec6f>, sofa::type::vector<sofa::type::Vec<6, float>>>();

} // namespace assist::sofaplugin
