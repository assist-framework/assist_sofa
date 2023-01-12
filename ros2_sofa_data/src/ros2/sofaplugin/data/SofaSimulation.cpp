#pragma once

#include <ros2/sofaplugin/data/SofaSimulation.h>
#include <ros2/flow/model/DataNode.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::sofaplugin {

	int SofaSimulationClass = flow::RegisterObject("SofaSimulation")
								.add<flow::DataNode<DataSofaSimulation> >();


}


