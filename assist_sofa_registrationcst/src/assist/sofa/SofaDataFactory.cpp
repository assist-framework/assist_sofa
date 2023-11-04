//#include <assist/sofa/data/FromSofaData.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/Mat.h>

#include <assist/image/data/ProjectionTypes.h>

#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/registrationcst/ProjectionTypes.h>
//#include <sofa/core/topology/BaseTopology.h>
#include <sofa/core/topology/BaseMeshTopology.h>


namespace assist::sofaplugin {
/*
template<>
void fromSofa(image::ProjectionMatrixData & d_flow,const sofa::registrationcst::ProjectionMatrixData & d_sofa) {

    Mat3x4d flowP;

    for(unsigned i=0; i<3; i++)
    {
        for(unsigned j=0; j<4; j++)
        {
            flowP[i][j] = d_sofa.getMatrix()[i][j];
        }
    }
    d_flow = image::ProjectionMatrixData(flowP);
}

template<>
void toSofa(const image::ProjectionMatrixData & d_flow, sofa::registrationcst::ProjectionMatrixData& d_sofa) {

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
*/


//typedef core::Rigid<3,double> Rigid;

//int regSofaConv = SofaDataFactory::RegisterClass()
//.add<image::ProjectionMatrixData, sofa::registrationcst::ProjectionMatrixData>()

//.add_copy<image::ProjectionMatrixData, sofa::registrationcst::ProjectionMatrixData>()
//;



int SofaProjectionMatrixData= core::RegisterObject("SofaProjectionMatrixData")
.add_data<sofa::registrationcst::ProjectionMatrixData>();

}

