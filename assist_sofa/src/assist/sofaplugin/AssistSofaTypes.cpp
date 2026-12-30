#include <assist/sofaplugin/AssistSofaTypes.h>

#include <assist/core/type/RigidTypes.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/core/topology/BaseMeshTopology.h>
#include <assist/core/type/vector.h>
#include <Eigen/Core>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/type/FileName.h>


namespace assist::sofaplugin {

template<>
void fromSofa(std::vector<Vec3d> & d_flow,const sofa::type::vector<sofa::type::Vec3> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(Vec3d(d_sofa[i].data()));
}

template<>
void toSofa(const std::vector<Vec3d> & d_flow,sofa::type::vector<sofa::type::Vec3d> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(sofa::type::Vec3d(d_flow[i][0],d_flow[i][1],d_flow[i][2]));
}

template<>
void fromSofa(std::vector<std::vector<Vec3d>>& target,
              const sofa::type::vector<sofa::type::vector<sofa::type::Vec3d>>& source) {
    target.resize(source.size());
    for (std::size_t group = 0; group < source.size(); ++group)
        fromSofa(target[group], source[group]);
}

template<>
void toSofa(const std::vector<std::vector<Vec3d>>& source,
            sofa::type::vector<sofa::type::vector<sofa::type::Vec3d>>& target) {
    target.resize(source.size());
    for (std::size_t group = 0; group < source.size(); ++group)
        toSofa(source[group], target[group]);
}

typedef core::Rigid<3,double> Rigid;
//typedef Rigid3dTypes::Coord Rigid;
typedef sofa::defaulttype::Rigid3dTypes::Coord RigidCoord3d;


template<>
void fromSofa(Rigid & d_flow, const RigidCoord3d & d_sofa) {
    d_flow.getCenter() = Vec3d(d_sofa[0],d_sofa[1],d_sofa[2]);
    d_flow.getOrientation() = Quat(d_sofa[3],d_sofa[4],d_sofa[5],d_sofa[6]);
//    std::cout << d_flow.getCenter() << std::endl;
//    std::cout << d_flow.getOrientation() << std::endl;
}


template<>
void toSofa(const Rigid & d_flow, RigidCoord3d & d_sofa) {
    d_sofa[0] = d_flow.getCenter()[0];
    d_sofa[1] = d_flow.getCenter()[1];
    d_sofa[2] = d_flow.getCenter()[2];
    d_sofa[3] = d_flow.getOrientation()[0];
    d_sofa[4] = d_flow.getOrientation()[1];
    d_sofa[5] = d_flow.getOrientation()[2];
    d_sofa[6] = d_flow.getOrientation()[3];
}

template<>
void fromSofa(Rigid & d_flow, const sofa::type::vector<RigidCoord3d> & d_sofa) {
    if(d_sofa.size())
    {
        d_flow.getCenter() = Vec3d(d_sofa[0][0], d_sofa[0][1], d_sofa[0][2]);
        d_flow.getOrientation() = Quat(d_sofa[0][3], d_sofa[0][4], d_sofa[0][5], d_sofa[0][6]);
    }
//    std::cout << d_flow.getCenter() << std::endl;
//    std::cout << d_flow.getOrientation() << std::endl;
}

template<>
void toSofa(const Quatd & d_flow, sofa::type::Quatd & d_sofa) {
    d_sofa.set(d_flow[0],d_flow[1],d_flow[2],d_flow[3]);
}

template<>
void fromSofa(Quatd & d_flow, const sofa::type::Quatd & d_sofa) {
    d_flow.set(d_sofa[0],d_sofa[1],d_sofa[2],d_sofa[3]);
}


template<>
void toSofa(const Rigid & d_flow, sofa::type::vector<RigidCoord3d> & d_sofa) {
    d_sofa.resize(1);
    d_sofa[0][0] = d_flow.getCenter()[0];
    d_sofa[0][1] = d_flow.getCenter()[1];
    d_sofa[0][2] = d_flow.getCenter()[2];
    d_sofa[0][3] = d_flow.getOrientation()[0];
    d_sofa[0][4] = d_flow.getOrientation()[1];
    d_sofa[0][5] = d_flow.getOrientation()[2];
    d_sofa[0][6] = d_flow.getOrientation()[3];
}


template<>
void fromSofa(std::vector<Rigid> & d_flow,const sofa::type::vector<RigidCoord3d> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
    {
        Rigid3dTypes d_flow_element ;
        d_flow_element.getCenter() = Vec3d(d_sofa.at(i)[0],d_sofa.at(i)[1],d_sofa.at(i)[2]);
        d_flow_element.getOrientation() = Quat(d_sofa.at(i)[3],d_sofa.at(i)[4],d_sofa.at(i)[5],d_sofa.at(i)[6]);
        d_flow.push_back(d_flow_element);
    }
}

template<>
void toSofa(const std::vector<Rigid> & d_flow,sofa::type::vector<RigidCoord3d> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
    {
        RigidCoord3d d_sofa_element;
        d_sofa_element[0] = d_flow.at(i).getCenter()[0];
        d_sofa_element[1] = d_flow.at(i).getCenter()[1];
        d_sofa_element[2] = d_flow.at(i).getCenter()[2];
        d_sofa_element[3] = d_flow.at(i).getOrientation()[0];
        d_sofa_element[4] = d_flow.at(i).getOrientation()[1];
        d_sofa_element[5] = d_flow.at(i).getOrientation()[2];
        d_sofa_element[6] = d_flow.at(i).getOrientation()[3];
        d_sofa.push_back(d_sofa_element);
    }
}

template<>
void fromSofa(std::vector<double> & d_flow, const sofa::type::vector<double> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(d_sofa[i]);
}

template<>
void toSofa(const std::vector<double> & d_flow, sofa::type::vector<double> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(d_flow[i]);
}

typedef sofa::Index Index;

template<>
void fromSofa(std::vector<Index> & d_flow, const sofa::type::vector<Index> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(d_sofa[i]);
}

template<>
void toSofa(const std::vector<Index> & d_flow, sofa::type::vector<Index> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(d_flow[i]);
}


template<>
void fromSofa(Vec3d & d_flow,const sofa::type::Vec3 & d_sofa) {
    d_flow.clear();
    d_flow = Vec3d(d_sofa.data());
}

template<>
void toSofa(const Vec3d & d_flow,sofa::type::Vec3 & d_sofa) {
    d_sofa.clear();
    d_sofa = sofa::type::Vec3d(d_flow[0],d_flow[1],d_flow[2]);
}


template<>
void fromSofa(std::vector<Vec3d> & d_flow,const sofa::type::Vec3 & d_sofa) {
    d_flow.clear();
    d_flow.push_back(Vec3d(d_sofa.data()));
}

template<>
void toSofa(const std::vector<Vec3d> & d_flow,sofa::type::Vec3 & d_sofa) {
    d_sofa.clear();
    if (d_flow[0].size())
        d_sofa = sofa::type::Vec3d(d_flow[0][0],d_flow[0][1],d_flow[0][2]);
    else
        d_sofa = sofa::type::Vec3d(0,0,0);
}




template<>
void fromSofa(Vec2i & d_flow,const sofa::core::topology::BaseMeshTopology::Edge & d_sofa) {
    d_flow = Vec2i(d_sofa[0],d_sofa[1]);
}

template<>
void toSofa(const Vec2i & d_flow, sofa::core::topology::BaseMeshTopology::Edge & d_sofa) {
    d_sofa = sofa::core::topology::BaseMeshTopology::Edge(d_flow[0],d_flow[1]);
}

template<>
void fromSofa(Vec3i & d_flow,const sofa::core::topology::BaseMeshTopology::Triangle & d_sofa) {
    d_flow = Vec3i(d_sofa[0],d_sofa[1],d_sofa[2]);
}

template<>
void toSofa(const Vec3i & d_flow, sofa::core::topology::BaseMeshTopology::Triangle & d_sofa) {
    d_sofa = sofa::core::topology::BaseMeshTopology::Triangle(d_flow[0],d_flow[1],d_flow[2]);
}

template<>
void fromSofa(Vec4i & d_flow,const sofa::core::topology::BaseMeshTopology::Tetra & d_sofa) {
    d_flow = Vec4i(d_sofa[0],d_sofa[1],d_sofa[2],d_sofa[3]);
}

template<>
void toSofa(const Vec4i & d_flow, sofa::core::topology::BaseMeshTopology::Tetra & d_sofa) {
    d_sofa = sofa::core::topology::BaseMeshTopology::Tetra(d_flow[0],d_flow[1],d_flow[2],d_flow[3]);
}



template<>
void fromSofa(std::vector<Vec2i> & d_flow,const sofa::type::vector<sofa::core::topology::BaseMeshTopology::Edge> & d_sofa) {
    d_flow.resize(d_sofa.size());
    for (unsigned i=0;i<d_sofa.size();i++)
    {
        fromSofa(d_flow[i],d_sofa[i]);
    }
}

template<>
void toSofa(const std::vector<Vec2i> & d_flow, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Edge> & d_sofa) {
    d_sofa.resize(d_flow.size());
    for (unsigned i=0;i<d_flow.size();i++)
    {
        toSofa(d_flow[i],d_sofa[i]);
    }
}

template<>
void fromSofa(std::vector<Vec2i> & d_flow,const sofa::type::vector<sofa::type::Vec2i> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(Vec2i(d_sofa[i].data()));
}

template<>
void toSofa(const std::vector<Vec2i> & d_flow,sofa::type::vector<sofa::type::Vec2i> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(sofa::type::Vec2i(d_flow[i][0],d_flow[i][1]));
}

template<>
void fromSofa(std::vector<Vec3i> & d_flow,const sofa::type::vector<sofa::type::Vec3i> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(Vec3i(d_sofa[i].data()));
}

template<>
void toSofa(const std::vector<Vec3i> & d_flow,sofa::type::vector<sofa::type::Vec3i> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(sofa::type::Vec3i(d_flow[i][0],d_flow[i][1],d_flow[i][2]));
}

template<>
void fromSofa(std::vector<Vec2u> & d_flow,const sofa::type::vector<sofa::type::Vec2u> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(Vec2u(d_sofa[i].data()));
}

template<>
void toSofa(const std::vector<Vec2u> & d_flow,sofa::type::vector<sofa::type::Vec2u> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(sofa::type::Vec2u(d_flow[i][0],d_flow[i][1]));
}


template<>
void fromSofa(std::vector<Vec3i> & d_flow,const sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle> & d_sofa) {
    d_flow.resize(d_sofa.size());
    for (unsigned i=0;i<d_sofa.size();i++)
    {
        fromSofa(d_flow[i],d_sofa[i]);
    }
}

template<>
void toSofa(const std::vector<Vec3i> & d_flow, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle> & d_sofa) {
    d_sofa.resize(d_flow.size());
    for (unsigned i=0;i<d_flow.size();i++)
    {
        toSofa(d_flow[i],d_sofa[i]);
    }
}

template<>
void fromSofa(std::vector<Vec4i> & d_flow,const sofa::type::vector<sofa::topology::Element<sofa::geometry::Tetrahedron>> & d_sofa) {
    d_flow.resize(d_sofa.size());
    for (unsigned i=0;i<d_sofa.size();i++)
    {
        fromSofa(d_flow[i],d_sofa[i]);
    }
}

template<>
void toSofa(const std::vector<Vec4i> & d_flow, sofa::type::vector<sofa::topology::Element<sofa::geometry::Tetrahedron>> & d_sofa) {
    d_sofa.resize(d_flow.size());
    for (unsigned i=0;i<d_flow.size();i++)
    {
        toSofa(d_flow[i],d_sofa[i]);
    }
}


typedef sofa::defaulttype::RigidDeriv<3,double> RigidDeriv3d;
typedef core::Rigid<3,double> Rigid3dTypes;
template<>
void fromSofa(Rigid3dTypes & d_flow, const RigidDeriv3d & d_sofa) {
    d_flow[0] = d_sofa[0];
    d_flow[1] = d_sofa[1];
    d_flow[2] = d_sofa[2];
    d_flow[3] = d_sofa[3];
    d_flow[4] = d_sofa[4];
    d_flow[5] = d_sofa[5];

}

template<>
void toSofa(const Rigid3dTypes & d_flow, RigidDeriv3d & d_sofa) {
     d_sofa[0] = d_flow[0];
     d_sofa[1] = d_flow[1];
     d_sofa[2] = d_flow[2];
     d_sofa[3] = d_flow[3];
     d_sofa[4] = d_flow[4];
     d_sofa[5] = d_flow[5];
}

template<>
void fromSofa(std::vector<Rigid3dTypes> & d_flow,const sofa::type::vector<RigidDeriv3d> & d_sofa) {
    d_flow.resize(d_sofa.size());
    for (unsigned i=0;i<d_sofa.size();i++)
    {
        fromSofa(d_flow[i],d_sofa[i]);
    }
}

template<>
void toSofa(const std::vector<Rigid3dTypes> & d_flow, sofa::type::vector<RigidDeriv3d> & d_sofa) {
    d_sofa.resize(d_flow.size());
    for (unsigned i=0;i<d_flow.size();i++)
    {
        toSofa(d_flow[i],d_sofa[i]);
    }
}


template<>
void fromSofa(Vec6d & d_flow,const sofa::type::Vec6 & d_sofa) {
    d_flow.clear();
    d_flow = Vec6d(d_sofa.data());
}

template<>
void toSofa(const Vec6d & d_flow,sofa::type::Vec6 & d_sofa) {
    d_sofa.clear();
    d_sofa = sofa::type::Vec6(d_flow[0], d_flow[1], d_flow[2],
                              d_flow[3], d_flow[4], d_flow[5]);
}


template<>
void fromSofa(Eigen::VectorXd &vector, const sofa::type::vector<double>& msg)
{
    vector.resize(msg.size());
    for(unsigned i =0; i<vector.size(); ++i)
    {
        vector[i] = msg[i];
    }
}


template<>
void toSofa(const Eigen::VectorXd  &vector,  sofa::type::vector<double>& msg)
{
    msg.resize(vector.size());
    for(unsigned i =0; i<vector.size(); ++i)
    {
        msg[i] = vector[i];
    }
}

template<>
void fromSofa(std::vector<std::vector<double>> &vector, const sofa::type::vector<sofa::type::vector<double>>& msg)
{
    vector.clear();
    vector.resize(msg.size());
    for(unsigned i =0; i<vector.size(); ++i)
    {
        vector[i].resize(msg[i].size());
        for (unsigned j=0; j<msg[i].size(); j++)
        {
            vector[i][j] = msg[i][j];
        }
    }
}


template<>
void toSofa(const std::vector<std::vector<double>>  &vector,  sofa::type::vector<sofa::type::vector<double>>& msg)
{
    msg.clear();
    msg.resize(vector.size());
    for(unsigned i =0; i<vector.size(); ++i)
    {
        msg[i].resize(vector[i].size());
        for (unsigned j=0; j<vector[i].size(); j++)
        {
            msg[i][j] = vector[i][j];
        }
    }
}


template<>
void fromSofa(core::Filename & d_flow, const std::string & d_sofa) {
    d_flow.setPath(d_sofa);
}

template<>
void toSofa(const core::Filename & d_flow, std::string & d_sofa) {
    d_sofa = d_flow.getPath();
}


template<>
void fromSofa(Vec6d & d_flow, const sofa::type::vector<double> & d_sofa) {
    d_flow.clear();
    if (d_sofa.size() == 6){
        for (unsigned i=0;i<6;i++){
            d_flow[i] = d_sofa[i];
        }
    }
}

template<>
void toSofa(const Vec6d & d_flow, sofa::type::vector<double> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0; i<6; i++){
        d_sofa.push_back(d_flow[i]);
    }
}


template<>
void fromSofa(std::vector<double> & d_flow, const sofa::type::Vec6d & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<6;i++){
        d_flow.push_back(d_sofa[i]);
    }
}

template<>
void toSofa(const std::vector<double> & d_flow, sofa::type::Vec6d & d_sofa) {
    d_sofa.clear();
    if (d_flow.size() == 6){
        for (unsigned i=0; i<6; i++){
            d_sofa[i] = d_flow[i];
        }
    }
}



template<>
void fromSofa(std::vector<float> & d_flow, const sofa::type::vector<double> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back((float)d_sofa[i]);
}

template<>
void toSofa(const std::vector<float> & d_flow, sofa::type::vector<double> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back((double)d_flow[i]);
}




// Assist topology components use unsigned fixed-size vectors while SOFA uses
// typed topology elements. Preserve all indices and their ordering with
// explicit copy conversions in both directions.
template<class SofaElement>
static void toSofaTopology3(const std::vector<Vec3u>& source,
                            sofa::type::vector<SofaElement>& target) {
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i)
        for (unsigned j = 0; j < 3; ++j)
            target[i][j] = source[i][j];
}

template<class SofaElement>
static void fromSofaTopology3(std::vector<Vec3u>& target,
                              const sofa::type::vector<SofaElement>& source) {
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i)
        for (unsigned j = 0; j < 3; ++j)
            target[i][j] = static_cast<unsigned>(source[i][j]);
}

template<class SofaElement>
static void toSofaTopology4(const std::vector<Vec4u>& source,
                            sofa::type::vector<SofaElement>& target) {
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i)
        for (unsigned j = 0; j < 4; ++j)
            target[i][j] = source[i][j];
}

template<class SofaElement>
static void fromSofaTopology4(std::vector<Vec4u>& target,
                              const sofa::type::vector<SofaElement>& source) {
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i)
        for (unsigned j = 0; j < 4; ++j)
            target[i][j] = static_cast<unsigned>(source[i][j]);
}

template<class SofaElement>
static void toSofaTopology8(const std::vector<Vec8u>& source,
                            sofa::type::vector<SofaElement>& target) {
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i)
        for (unsigned j = 0; j < 8; ++j)
            target[i][j] = source[i][j];
}

template<class SofaElement>
static void fromSofaTopology8(std::vector<Vec8u>& target,
                              const sofa::type::vector<SofaElement>& source) {
    target.resize(source.size());
    for (std::size_t i = 0; i < source.size(); ++i)
        for (unsigned j = 0; j < 8; ++j)
            target[i][j] = static_cast<unsigned>(source[i][j]);
}

template<>
void toSofa(const std::vector<Vec3u>& source,
            sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle>& target) {
    toSofaTopology3(source, target);
}
template<>
void fromSofa(std::vector<Vec3u>& target,
              const sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle>& source) {
    fromSofaTopology3(target, source);
}

template<>
void toSofa(const std::vector<Vec4u>& source,
            sofa::type::vector<sofa::core::topology::BaseMeshTopology::Quad>& target) {
    toSofaTopology4(source, target);
}
template<>
void fromSofa(std::vector<Vec4u>& target,
              const sofa::type::vector<sofa::core::topology::BaseMeshTopology::Quad>& source) {
    fromSofaTopology4(target, source);
}
template<>
void toSofa(const std::vector<Vec4u>& source,
            sofa::type::vector<sofa::core::topology::BaseMeshTopology::Tetrahedron>& target) {
    toSofaTopology4(source, target);
}
template<>
void fromSofa(std::vector<Vec4u>& target,
              const sofa::type::vector<sofa::core::topology::BaseMeshTopology::Tetrahedron>& source) {
    fromSofaTopology4(target, source);
}

template<>
void toSofa(const std::vector<Vec8u>& source,
            sofa::type::vector<sofa::core::topology::BaseMeshTopology::Hexahedron>& target) {
    toSofaTopology8(source, target);
}
template<>
void fromSofa(std::vector<Vec8u>& target,
              const sofa::type::vector<sofa::core::topology::BaseMeshTopology::Hexahedron>& source) {
    fromSofaTopology8(target, source);
}

template<>
void fromSofa(Rigid & d_flow, const sofa::type::vector<sofa::type::Vec3d> & d_sofa) {
    d_flow.getCenter().x() = d_sofa[0].x();
    d_flow.getCenter().y() = d_sofa[0].y();
    d_flow.getCenter().z() = d_sofa[0].z();
}

template<>
void toSofa(const Rigid & d_flow, sofa::type::vector<sofa::type::Vec3d> & d_sofa) {
    d_sofa.clear();
    d_sofa.resize(1);
    d_sofa[0].x() = d_flow.getCenter()[0];
    d_sofa[0].y() = d_flow.getCenter()[1];
    d_sofa[0].z() = d_flow.getCenter()[2];
}




int regSofaConv = RegisterSofaTypeConversion()
.add<Vec2i,sofa::core::topology::BaseMeshTopology::Edge>()
.add<Vec3i,sofa::core::topology::BaseMeshTopology::Triangle>()
.add<Vec4i,sofa::core::topology::BaseMeshTopology::Tetra>()
.add<std::vector<Vec3d>, sofa::type::vector<sofa::type::Vec3d>>()
.add<std::vector<std::vector<Vec3d>>, sofa::type::vector<sofa::type::vector<sofa::type::Vec3d>>>()
.add<std::vector<Vec3u>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle>>()
.add<std::vector<Vec4u>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Quad>>()
.add<std::vector<Vec4u>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Tetrahedron>>()
.add<std::vector<Vec8u>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Hexahedron>>()
.add<Rigid, RigidCoord3d>()
.add<Quatd, sofa::type::Quatd>()
.add<std::vector<Rigid>, sofa::type::vector<RigidCoord3d>>()
.add<std::vector<double>, sofa::type::vector<double>>()
.add<std::vector<std::vector<double>>, sofa::type::vector<sofa::type::vector<double>>>()
.add<std::vector<Index>, sofa::type::vector<Index>>()
.add<std::vector<unsigned>, sofa::type::vector<Index>>()
.add<Vec3d, sofa::type::Vec3d>()
.add<Vec6d, sofa::type::Vec6d>()
.add<std::vector<Vec3d>, sofa::type::Vec3d>()
.add<std::vector<Vec2i>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Edge> >()
.add<std::vector<Vec3i>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle> >()
.add<std::vector<Vec4i>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Tetra> >()
.add<Rigid3dTypes,RigidDeriv3d>()
.add<std::vector<Rigid3dTypes>, sofa::type::vector<RigidDeriv3d>>()
.add<Rigid, sofa::type::vector<RigidCoord3d>>()
.add<std::vector<Vec2u>, sofa::type::vector<sofa::type::Vec2u>>()
.add<std::vector<Vec2i>, sofa::type::vector<sofa::type::Vec2i>>()
.add<std::vector<Vec3i>, sofa::type::vector<sofa::type::Vec3i>>()
.add<Eigen::VectorXd, sofa::type::vector<double>>()
.add<core::Filename, std::string>()
.add<Vec6d, sofa::type::vector<double>>()
.add<std::vector<double>, sofa::type::Vec6d>()
.add<std::vector<float>, sofa::type::vector<double>>()
.add<Rigid, sofa::type::vector<sofa::type::Vec3d>>()
;

;

}
