//#include <ros2/sofaplugin/data/FromSofaData.h>
#include <ros2/sofaplugin/data/SofaDataFactory.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/type/RigidTypes.h>
#include <ros2/flow/type/Mat.h>

#include <ros2/opencvplugin/data/ProjectionTypes.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/registrationcst/ProjectionTypes.h>
//#include <sofa/core/topology/BaseTopology.h>
#include <sofa/core/topology/BaseMeshTopology.h>


namespace ros2::sofaplugin {

static SofaDataFactory * s_factory = NULL;




template<>
void fromSofa(opencvplugin::ProjectionMatrixData & d_flow,const sofa::registrationcst::ProjectionMatrixData & d_sofa) {

    Mat3x4d flowP;

    for(unsigned i=0; i<3; i++)
    {
        for(unsigned j=0; j<4; j++)
        {
            flowP[i][j] = d_sofa.getMatrix()[i][j];
        }
    }
    d_flow = opencvplugin::ProjectionMatrixData(flowP);
}

template<>
void toSofa(const opencvplugin::ProjectionMatrixData & d_flow, sofa::registrationcst::ProjectionMatrixData& d_sofa) {

    sofa::type::Mat3x4d sofaP;

    for(unsigned i=0; i<3; i++)
    {
        for(unsigned j=0; j<4; j++)
        {
            sofaP[i][j] = d_flow.getMatrix()[i][j];
        }
    }
    d_sofa = sofa::registrationcst::ProjectionMatrixData(sofaP);
}



typedef flow::Rigid<3,double> Rigid;

int regSofaConv = SofaDataFactory::RegisterClass()
.add_copy<opencvplugin::ProjectionMatrixData, sofa::registrationcst::ProjectionMatrixData>("sofa::registrationcst::ProjectionMatrixData")
;
}

