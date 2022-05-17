#include <ros2/sofaplugin/FromSofaData.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

static SofaDataFactory * s_factory = NULL;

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




int regSofaConv = SofaDataFactory::RegisterClass()
.add_cast<int,int>()
.add_cast<double,double>()
.add_cast<std::string,std::string>()
.add_copy<std::vector<Vec3d>,sofa::type::vector<sofa::type::Vector3> >()
;

}

