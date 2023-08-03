#pragma once

//#include <assist/sofa/FromSofaData.h>
#include <assist/sofa/task/ToSofaData.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/sofa/task/FromSofaData.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/RigidTypes.h>
#include <sofa/defaulttype/RigidTypes.h>
//#include <sofa/core/topology/BaseTopology.h>
#include <sofa/core/topology/BaseMeshTopology.h>
#include <assist/core/type/vector.h>

namespace assist::sofaplugin {

typedef core::Rigid<3, double> Rigid3dTypes;

template<class FLOW_T, class SOFA_T>
void DataToSofa_Copy<FLOW_T, SOFA_T>::installTask()
{
    m_owner->installTask("sofaDataModification", [this](core::TaskEvent *)
     {
         static_cast<ToSofaData *>(m_owner)->changePathIfDirty();
         update();
     })
    .template addInputs<core::TaskInput_OnEvent<core::TaskEvent_Modification> >({&m_flowData})
    .template addRequirements<core::TaskRequirement_Connected>({&m_flowData});

}

template<class FLOW_T, class SOFA_T>
void DataToSofa_Copy<FLOW_T, SOFA_T>::update()
{
	if (!m_flowData.isConnected() || !m_dataSofa) return;

	toSofa(m_flowData.getValue(), *m_dataSofa->beginEdit());
	m_dataSofa->endEdit();

}

template<class FLOW_T, class SOFA_T>
sofaFactoryKey DataToSofa_Copy<FLOW_T, SOFA_T>::getTypes()
{
	return SofaDataFactory::computeKey<FLOW_T, SOFA_T>();
}


template<class FLOW_T, class SOFA_T>
void DataFromSofa_Copy<FLOW_T, SOFA_T>::update()
{

	if (!m_flowData.isConnected() || !m_dataSofa) return;

	core::helper::AdvancedTimer::stepBegin(m_owner->getName());

	fromSofa<FLOW_T, SOFA_T>(m_flowData.beginEdit(), m_dataSofa->getValue());

	m_flowData.endEdit();

	core::helper::AdvancedTimer::stepEnd(m_owner->getName());

}

template<class FLOW_T, class SOFA_T>
sofaFactoryKey DataFromSofa_Copy<FLOW_T, SOFA_T>::getTypes()
{
	return SofaDataFactory::computeKey<FLOW_T, SOFA_T>();
}
}
