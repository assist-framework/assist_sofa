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
#include <sofa/simulation/MutationListener.h>
#include <assist/core/model/links/Params.h>

namespace assist::sofaplugin {

class SofaObject;
class SofaNode;

class BaseDataSofaContext : public sofa::simulation::MutationListener {
public:

    BaseDataSofaContext()
    : m_dirty(false) {}

    bool getDirty() const { return m_dirty; }

    void setDirty(bool dirty) const { m_dirty = dirty; }

    virtual size_t getSofaId() const = 0;

    void onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override;

    void onEndAddObject(sofa::simulation::Node * /*parent*/, sofa::core::objectmodel::BaseObject * child) override;

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override;

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) override;

    virtual sofa::simulation::Node * getRoot() const { return NULL; }

    virtual core::BaseDataContainer * getDataContainer() const { return NULL; }

    inline friend std::istream& operator >> ( std::istream& in, BaseDataSofaContext& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const BaseDataSofaContext& ) { return out; }

//    void sleepChanged(sofa::simulation::Node *node) override
//    { std::cout << "sleepChanged" << std::endl; }

//    void onBeginAddChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override
//    { std::cout << "onBeginAddChild" << std::endl; }

//    void onBeginAddObject(sofa::simulation::Node *parent, sofa::core::objectmodel::BaseObject *object) override
//    { std::cout << "onBeginAddObject" << std::endl; }

//    void onBeginAddSlave(sofa::core::objectmodel::BaseObject *master, sofa::core::objectmodel::BaseObject *slave) override
//    { std::cout << "onBeginAddSlave" << std::endl; }

//    void onBeginRemoveSlave(sofa::core::objectmodel::BaseObject *master, sofa::core::objectmodel::BaseObject *slave) override
//    { std::cout << "onBeginRemoveSlave" << std::endl; }

//    void onEndRemoveChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) override
//    { std::cout << "onEndRemoveChild" << std::endl; }

//    void onEndRemoveObject(sofa::simulation::Node *parent, sofa::core::objectmodel::BaseObject *object) override
//    { std::cout << "onEndRemoveObject" << std::endl; }

//    void onEndAddSlave(sofa::core::objectmodel::BaseObject *master,sofa::core::objectmodel::BaseObject *slave) override
//    { std::cout << "onEndAddSlave" << std::endl; }

//    void onEndRemoveSlave(sofa::core::objectmodel::BaseObject *master,sofa::core::objectmodel::BaseObject *slave) override
//    { std::cout << "onEndRemoveSlave" << std::endl; }

    std::shared_ptr<SofaObject> getAssistNode(sofa::core::objectmodel::BaseObject * o);

    std::shared_ptr<SofaNode> getAssistNode(sofa::simulation::Node * o);

    virtual core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseObject *) = 0;

    virtual core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseNode *) = 0;

protected:
    mutable bool m_dirty;
};

}
