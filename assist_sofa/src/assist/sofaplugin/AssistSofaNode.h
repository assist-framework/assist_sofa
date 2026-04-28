#pragma once

#include <assist/core/model/Context.h>
#include <sofa/core/objectmodel/BaseData.h>

#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>

#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

class AssistSofaNodeWrapper : public virtual SofaConnectableOwner,
                              public virtual core::InternalDataOwner {
public:

    virtual sofa::simulation::Node * getSofaObject() const = 0;

    const char * getName() const { return getSofaObject()->getName().c_str(); }

    Iterable<core::Connection> getConnections() const {
        auto res = core::makeMultiIterable<core::Connection>();

        for (unsigned i=0;i<getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(std::move(c_child));
        }

        for (unsigned i=0;i<getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(std::move(c_child));
        }

        return res;
    }

//    bool isChild(core::BaseConnectableOwner * o) {
//        if (o == this) return true;

////        for (unsigned i=0;i<this->getSofaObject()->object.size();i++) {
////            auto assist = toAssistObject(this->getSofaObject()->object[i].get());
////            if (assist == NULL) continue;
////            if (assist->isChild(o)) return true;
////        }

//        for (unsigned i=0;i<this->getSofaObject()->child.size();i++) {
//            auto assist = toAssistNode(this->getSofaObject()->child[i].get());
//            if (assist == NULL) continue;
//            if (assist->isChild(o)) return true;
//        }

//        return false;
//    }

//    Iterable<core::BaseConnectable> getConnectable() const {
//        return core::makeEmptyIterable<core::BaseConnectable>();
//    }


};



class AssistSofaNode : public virtual AssistSofaNodeWrapper,
                       public virtual core::InternalDataOwner {
public:

    AssistSofaNode(sofa::simulation::Node * node)
    : m_node(node)
    , m_internalData(this) {}

    core::InternalDataContainer & internalData() override { return m_internalData; }

    sofa::simulation::Node * getSofaObject() const override { return m_node; }

//    core::ContainerContext * getContainerContext() const  { return getConnectableOwner()->getContainerContext(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    core::BaseConnectableOwner * getConnectableOwner() const override;

private:
    sofa::simulation::Node * m_node;
    core::InternalDataContainer m_internalData;
};


}

