#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>

namespace assist::sofaplugin {

	int SofaSimulationClass = core::RegisterObject("SofaSimulation")
								.add<core::DataNode<DataSofaSimulation> >();


}


