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
#include <assist/core/model/links/DataLinks.h>

namespace assist::sofaplugin {

class SofaObject;
class SofaNode;

class BaseDataSofaContext  {
public:

    virtual size_t getSofaId() const = 0;

    virtual sofa::simulation::Node * getSofaObject() const = 0;

    virtual void setAssistContext(BaseDataSofaContext*) = 0;

    virtual sofa::simulation::Node * getRoot() const = 0;

    static std::shared_ptr<SofaObject> getAssistObject(sofa::core::objectmodel::BaseObject * o);

    static BaseDataSofaContext * getAssistNode(sofa::simulation::Node * o);

    static BaseDataSofaContext * getAssistContext(sofa::core::objectmodel::BaseContext *o);

    static BaseDataSofaContext * getAssistContext(sofa::core::objectmodel::BaseNode * o);

//    virtual core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseObject *) = 0;

//    virtual core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseNode *) = 0;

};

}
