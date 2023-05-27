//#include <assist/sofa/FromSofaData.h>
#include <assist/sofa/task/ToSofaData.h>
#include <assist/sofa/task/FromSofaData.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/RigidTypes.h>
#include <sofa/defaulttype/RigidTypes.h>
//#include <sofa/core/topology/BaseTopology.h>
#include <sofa/core/topology/BaseMeshTopology.h>
#include <assist/core/type/vector.h>


namespace assist::sofaplugin {

static SofaDataFactory * s_factory = NULL;
typedef core::Rigid<3,double> Rigid3dTypes;

template<class FLOW_T,class SOFA_T>
void DataToSofa_Copy<FLOW_T,SOFA_T>::installTask()
{
    m_owner->installTask({&m_flowData}, [this]()
	{
		static_cast<ToSofaData*>(m_owner)->changePathIfDirty();
		notify_data_change();
	},"sofaDataModification");

}

template<class FLOW_T,class SOFA_T>
void DataToSofa_Copy<FLOW_T,SOFA_T>::notify_data_change()
{

    if (!m_flowData.isConnected() || !m_dataSofa) return;

//    static_cast<ToSofaData*>(m_owner)->execute();

    toSofa(m_flowData.getValue(),*m_dataSofa->beginEdit());
    m_dataSofa->endEdit();

}


template<class FLOW_T,class SOFA_T>
void DataFromSofa_Copy<FLOW_T,SOFA_T>::update () {

//    std::cout<<"FROM SOFA"<<std::endl;
    if (!m_flowData.isConnected() || !dynamic_cast<FromSofaData*>(m_flowData.getOwner())->d_simulation.isConnected()) return;
	core::helper::AdvancedTimer::stepBegin(m_owner->getName());

    fromSofa<FLOW_T,SOFA_T>(m_flowData.beginEdit(),m_dataSofa->getValue());
    m_flowData.endEdit();
    core::helper::AdvancedTimer::stepEnd(m_owner->getName());

}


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
void fromSofa(Vec3d & d_flow,const sofa::type::Vector3 & d_sofa) {
    d_flow.clear();
    d_flow = Vec3d(d_sofa.data());
}

template<>
void toSofa(const Vec3d & d_flow,sofa::type::Vector3 & d_sofa) {
    d_sofa.clear();
    d_sofa = sofa::type::Vector3(d_flow.data());
}


template<>
void fromSofa(std::vector<Vec3d> & d_flow,const sofa::type::Vector3 & d_sofa) {
    d_flow.clear();
    d_flow.push_back(Vec3d(d_sofa.data()));
}

template<>
void toSofa(const std::vector<Vec3d> & d_flow,sofa::type::Vector3 & d_sofa) {
    d_sofa.clear();
    d_sofa = sofa::type::Vector3(d_flow[0].data());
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
        d_sofa.push_back(sofa::type::Vec2i(d_flow[i].data()));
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
        d_sofa.push_back(sofa::type::Vec2u(d_flow[i].data()));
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
void fromSofa(Vec6d & d_flow,const sofa::type::Vector6 & d_sofa) {
    d_flow.clear();
    d_flow = Vec6d(d_sofa.data());
}

template<>
void toSofa(const Vec6d & d_flow,sofa::type::Vector6 & d_sofa) {
    d_sofa.clear();
    d_sofa = sofa::type::Vector6(d_flow.data());
}




typedef core::Rigid<3,double> Rigid;

int regSofaConv = SofaDataFactory::RegisterClass()
.add_cast<int,int>("int")
.add_cast<double,double>("double")
.add_cast<bool,bool>("bool")
.add_cast<std::string,std::string>("std::string")
.add_copy<Vec2i,sofa::core::topology::BaseMeshTopology::Edge>("sofa::core::topology::BaseMeshTopology::Edge")
.add_copy<Vec3i,sofa::core::topology::BaseMeshTopology::Triangle>("sofa::core::topology::BaseMeshTopology::Triangle")
.add_copy<Vec4i,sofa::core::topology::BaseMeshTopology::Tetra>("sofa::core::topology::BaseMeshTopology::Tetra")
.add_copy<std::vector<Vec3d>, sofa::type::vector<sofa::type::Vec3d>>("sofa::type::vector<sofa::type::Vec3d>")
.add_copy<Rigid, RigidCoord3d>("RigidCoord3d")
.add_copy<std::vector<Rigid>, sofa::type::vector<RigidCoord3d>>("sofa::type::vector<RigidCoord3d>")
.add_copy<std::vector<double>, sofa::type::vector<double>>("sofa::type::vector<double>")
.add_copy<std::vector<Index>, sofa::type::vector<Index>>("sofa::type::vector<Index>")
.add_copy<std::vector<unsigned>, sofa::type::vector<Index>>("sofa::type::vector<Index>")
//.add_copy<std::vector<Index>, sofa::type::vector<unsigned>>()
.add_copy<Vec3d, sofa::type::Vec3d>("sofa::type::Vec3d")
.add_copy<Vec6d, sofa::type::Vec6d>("sofa::type::Vec6d")
.add_copy<std::vector<Vec3d>, sofa::type::Vec3d>("std::vector<Vec3d>")
.add_copy<std::vector<Vec2i>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Edge> >("sofa::type::vector<sofa::core::topology::BaseMeshTopology::Edge>")
.add_copy<std::vector<Vec3i>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle> >("sofa::type::vector<sofa::core::topology::BaseMeshTopology::Triangle")
.add_copy<std::vector<Vec4i>, sofa::type::vector<sofa::core::topology::BaseMeshTopology::Tetra> >("sofa::type::vector<sofa::core::topology::BaseMeshTopology::Tetra")
.add_copy<Rigid3dTypes,RigidDeriv3d>("RigidDeriv3d")
.add_copy<std::vector<Rigid3dTypes>, sofa::type::vector<RigidDeriv3d>>("sofa::type::vector<RigidDeriv3d>")
.add_copy<Rigid, sofa::type::vector<RigidCoord3d>>("Rigid->sofa::type::vector<RigidCoord3d>")
.add_copy<std::vector<Vec2u>, sofa::type::vector<sofa::type::Vec2u>>("sofa::type::vector<sofa::type::Vec2u>")
.add_copy<std::vector<Vec2i>, sofa::type::vector<sofa::type::Vec2i>>("sofa::type::vector<sofa::type::Vec2i>")
;
}

