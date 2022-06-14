#include <ros2/sofaplugin/FromSofaData.h>
#include <ros2/sofaplugin/SofaDataFactory.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/type/RigidTypes.h>
#include <sofa/defaulttype/RigidTypes.h>

namespace ros2::sofaplugin {

static SofaDataFactory * s_factory = NULL;
typedef flow::Rigid<3,double> Rigid3dTypes;

//typedef sofa::defaulttype::RigidCoord<3,double> RigidCoord;

SofaDataFactory * SofaDataFactory::getFactory() {
    if (s_factory == NULL) s_factory = new SofaDataFactory();
    return s_factory;
}

template<>
void fromSofa(std::vector<Vec3d> & d_flow,const sofa::type::vector<sofa::type::Vector3> & d_sofa) {
    d_flow.clear();
    for (unsigned i=0;i<d_sofa.size();i++)
        d_flow.push_back(Vec3d(d_sofa[i].data()));
}

template<>
void toSofa(const std::vector<Vec3d> & d_flow,sofa::type::vector<sofa::type::Vector3> & d_sofa) {
    d_sofa.clear();
    for (unsigned i=0;i<d_flow.size();i++)
        d_sofa.push_back(sofa::type::Vector3(d_flow[i].data()));
}

typedef flow::Rigid<3,double> Rigid3dTypes;
typedef Rigid3dTypes::Coord Rigid;
typedef sofa::defaulttype::Rigid3dTypes::Coord RigidCoord3d;

template<>
void fromSofa(Rigid3dTypes & d_flow, const RigidCoord3d & d_sofa) {

    d_flow.getCenter() = Vec3d(d_sofa[0],d_sofa[1],d_sofa[2]);
    d_flow.getOrientation() = Quat(d_sofa[3],d_sofa[4],d_sofa[5],d_sofa[6]);

//    std::cout << d_flow.getCenter() << std::endl;
//    std::cout << d_flow.getOrientation() << std::endl;
}

template<>
void toSofa(const Rigid3dTypes & d_flow, RigidCoord3d & d_sofa) {
    d_sofa[0] = d_flow.getCenter()[0];
    d_sofa[1] = d_flow.getCenter()[1];
    d_sofa[2] = d_flow.getCenter()[2];
    d_sofa[3] = d_flow.getOrientation()[0];
    d_sofa[4] = d_flow.getOrientation()[1];
    d_sofa[5] = d_flow.getOrientation()[2];
    d_sofa[6] = d_flow.getOrientation()[3];
}


//template<>
//void fromSofa(std::vector<Rigid3dTypes> & d_flow,const sofa::type::vector<RigidCoord3d> & d_sofa) {
//    d_flow.clear();
//    for (unsigned i=0;i<d_sofa.size();i++)
//        d_flow.push_back(Rigid3dTypes(d_sofa[i]));
//}

//template<>
//void toSofa(const std::vector<Rigid3dTypes> & d_flow,sofa::type::vector<RigidCoord3d> & d_sofa) {
//    d_sofa.clear();
//    for (unsigned i=0;i<d_flow.size();i++)
//        d_sofa.push_back(RigidCoord3d(d_flow[i].data()));
//}


int regSofaConv = SofaDataFactory::RegisterClass()
.add_cast<int,int>()
.add_cast<double,double>()
.add_cast<std::string,std::string>()
.add_copy<std::vector<Vec3d>,sofa::type::vector<sofa::type::Vector3> >()
.add_copy<Rigid3dTypes, RigidCoord3d >()
//.add_copy<std::vector<Rigid3dTypes>, std::vector<RigidCoord3d>>()
;

}

