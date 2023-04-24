#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <sofa/simulation/common/init.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/core/objectmodel/BaseNode.h>
#include <sofa/simulation/graph/DAGNode.h>

namespace assist::sofaplugin {


class DataSofaSimulation {
public:

	DataSofaSimulation() : m_root(NULL) {}

	friend std::istream& operator >> ( std::istream& in, DataSofaSimulation & ) { return in; }

	/// Write to an output stream
	friend std::ostream& operator << ( std::ostream& out, const DataSofaSimulation & ) { return out; }

	sofa::simulation::Node::SPtr getRoot() const { return m_root; }

	void setRoot(sofa::simulation::Node::SPtr s) { m_root = s; }

	void stepSimulation() const {
		sofa::simulation::getSimulation()->animate(m_root.get(),m_root->getDt());

	}

private:
   sofa::simulation::Node::SPtr m_root;
};

}
