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
#include <assist/core/model/InternalData.h>

namespace assist::sofaplugin {

class BaseDataSofaContext : public core::ParametricContainer {
public:

    BaseDataSofaContext() : m_dirty(false) {}

    virtual sofa::simulation::Node::SPtr getRoot() const = 0;

    bool getDirty() const { return m_dirty; }
    void setDirty(bool dirty) const { m_dirty = dirty; }

protected:
    mutable bool m_dirty;
};

class DataSofaSimulation : public BaseDataSofaContext {
public:

    DataSofaSimulation() : m_root(NULL) {}

	friend std::istream& operator >> ( std::istream& in, DataSofaSimulation & ) { return in; }

	/// Write to an output stream
	friend std::ostream& operator << ( std::ostream& out, const DataSofaSimulation & ) { return out; }

    sofa::simulation::Node::SPtr getRoot() const { return m_root; }

    void setRoot(sofa::simulation::Node::SPtr s) { m_root = s; m_dirty= true; }

	void stepSimulation() const {
		sofa::simulation::getSimulation()->animate(m_root.get(),m_root->getDt());

	}

    void reset() const {
        sofa::simulation::getSimulation()->reset(m_root.get());

    }

	void addObject(sofa::core::sptr<sofa::core::objectmodel::BaseObject> obj, sofa::core::objectmodel::BaseContext* ctx,sofa::core::objectmodel::TypeOfInsertion TOI)
	{
		if(ctx)
			ctx->addObject(obj, TOI);

        m_addedObjects.insert(obj);
	}

	void removeObject(sofa::core::sptr<sofa::core::objectmodel::BaseObject> obj)
	{
		if(m_root)
			m_root->getContext()->removeObject(obj);
		m_addedObjects.erase(obj);

	}

	const std::set<sofa::core::sptr<sofa::core::objectmodel::BaseObject>> & getAddedObjects() const
	{
		return m_addedObjects;
	}

	void delAddedObjects()
	{
		m_addedObjects.clear();
	}

private:
   sofa::simulation::Node::SPtr m_root;
   std::set<sofa::core::sptr<sofa::core::objectmodel::BaseObject>> m_addedObjects;
};

}
